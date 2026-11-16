"""Black-box API regression tests. Starts and stops its own server (stdlib only)."""
import concurrent.futures
import json
import os
import socket
import subprocess
import sys
import time
import urllib.error
import urllib.request

with socket.socket() as probe:
    probe.bind(('127.0.0.1', 0))
    port = probe.getsockname()[1]
base = f'http://127.0.0.1:{port}/api'
environment = dict(os.environ, PORT=str(port), BATTLESHIP_ORIGIN='http://localhost:5173')
server = subprocess.Popen([sys.argv[1]], env=environment, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
checks = 0

def check(condition, message):
    global checks
    checks += 1
    if not condition:
        raise AssertionError(message)

def request(path, body=None, method=None, origin=None, expected=200, raw=None):
    headers = {'Content-Type': 'application/json'}
    if origin:
        headers['Origin'] = origin
    payload = raw if raw is not None else json.dumps(body).encode() if body is not None else None
    req = urllib.request.Request(base + path, data=payload, headers=headers, method=method)
    try:
        result = urllib.request.urlopen(req, timeout=3)
    except urllib.error.HTTPError as error:
        result = error
    content = result.read()
    check(result.status == expected, f'{path}: expected {expected}, got {result.status}: {content!r}')
    return json.loads(content) if content else None, result.headers

try:
    for attempt in range(80):
        if server.poll() is not None:
            raise RuntimeError('Test server exited before becoming ready')
        try:
            request('/health')
            break
        except (urllib.error.URLError, ConnectionError):
            time.sleep(.1)
    else:
        raise RuntimeError('Server startup timed out')

    state, headers = request('/games', method='POST', origin='http://localhost:5173', expected=201)
    game_id = state['id']
    path = f'/games/{game_id}'
    check(headers['Access-Control-Allow-Origin'] == 'http://localhost:5173', 'CORS allowlist')
    check(headers['Cache-Control'] == 'no-store', 'private state is not cached')
    request('/games', method='POST', origin='https://untrusted.example', expected=403)
    _, headers = request(path + '/ships', method='OPTIONS', origin='http://localhost:5173', expected=204)
    check('POST' in headers['Access-Control-Allow-Methods'], 'preflight permits POST')
    request('/games/not-found', expected=404)
    request(path + '/ships', method='POST', raw=b'{broken', expected=400)
    request(path + '/ships', {'revision': 0, 'row': True, 'col': 0}, expected=400)
    request(path + '/ships', {'revision': 0, 'row': .5, 'col': 0}, expected=400)
    request(path + '/ships', {'revision': 0, 'row': 10, 'col': 0}, expected=400)
    request(path + '/orientation', {'revision': 0, 'orientation': 'diagonal'}, expected=400)
    request(path + '/attacks', {'revision': 0, 'row': 0, 'col': 0}, expected=409)

    def action(name, **body):
        global state
        state, _ = request(path + '/' + name, {'revision': state['revision'], **body})
        return state

    preview, _ = request(path + '/preview', {'revision': 0, 'row': 0, 'col': 8})
    check(not preview['valid'] and len(preview['cells']) == 5, 'preview includes invalid span')
    for row in range(5):
        action('ships', row=row, col=0)
    check(state['handoff'] and 'ownBoard' not in state and 'fleet' not in state, 'setup handoff redacts private state')
    state, _ = request(path)
    check('ownBoard' not in state, 'GET cannot bypass handoff')
    request(path + '/ships', {'revision': state['revision'], 'row': 0, 'col': 0}, expected=409)
    action('handoff')
    check(all(cell == 'water' for row in state['enemyBoard'] for cell in row), 'player one ships never disclosed')
    action('orientation', orientation='vertical')
    action('orientation', orientation='horizontal')
    for row in range(5):
        action('ships', row=row, col=0)
    check(state['handoff'] and state['currentPlayer'] == 1, 'battle begins with secure handoff')
    action('handoff')
    check(all(cell == 'water' for row in state['enemyBoard'] for cell in row), 'player two ships never disclosed')
    old_revision = state['revision']
    action('attacks', row=0, col=0)
    check(state['currentPlayer'] == 1 and not state['handoff'], 'hit retains turn')
    check(state['enemyBoard'][0][0] == 'hit' and state['enemyBoard'][0][1] == 'water', 'only hit cell disclosed')
    request(path + '/attacks', {'revision': old_revision, 'row': 0, 'col': 1}, expected=409)
    request(path + '/attacks', {'revision': state['revision'], 'row': 0, 'col': 0}, expected=409)
    action('attacks', row=9, col=9)
    check(state['handoff'] and state['currentPlayer'] == 2 and 'ownBoard' not in state, 'miss hides new player fleet')
    action('handoff')
    action('attacks', row=9, col=9)
    action('handoff')
    for row, size in enumerate([5, 4, 3, 3, 2]):
        for col in range(size):
            if (row, col) != (0, 0):
                action('attacks', row=row, col=col)
    check(state['winner'] == 1 and state['phase'] == 'finished', 'complete victory over HTTP')
    check('ownBoard' not in state and 'enemyBoard' not in state, 'winner screen retains privacy')
    request(path + '/attacks', {'revision': state['revision'], 'row': 9, 'col': 8}, expected=409)
    action('reset')
    check(state['handoff'] and state['winner'] is None, 'reset enters handoff')
    action('handoff')
    check(state['placedCount'] == 0, 'reset clears fleet')
    revision = state['revision']
    # Simulate duplicate concurrent button clicks. Exactly one mutation must win.
    def concurrent_place(_):
        req = urllib.request.Request(base + path + '/ships', data=json.dumps({'revision': revision, 'row': 0, 'col': 0}).encode(), headers={'Content-Type': 'application/json'})
        try:
            with urllib.request.urlopen(req, timeout=3) as result:
                return result.status
        except urllib.error.HTTPError as error:
            return error.code
    with concurrent.futures.ThreadPoolExecutor(max_workers=2) as executor:
        statuses = list(executor.map(concurrent_place, range(2)))
    check(sorted(statuses) == [200, 409], 'concurrent stale mutations rejected')
    other, _ = request('/games', method='POST', expected=201)
    check(other['id'] != game_id and other['placedCount'] == 0, 'sessions are isolated')
    print(f'{checks} HTTP checks passed')
finally:
    server.terminate()
    try:
        server.wait(timeout=5)
    except subprocess.TimeoutExpired:
        server.kill()
        server.wait()
