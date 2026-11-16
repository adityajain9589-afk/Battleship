import { useEffect, useRef, useState } from 'react';
import Board from './components/Board';
import Fleet from './components/Fleet';
import { api, errorMessage } from './services/api';

function Radar() { return <div className="radar" aria-hidden="true"><div className="radar-ring inner"/><div className="radar-ring middle"/><div className="radar-cross"/><div className="radar-sweep"/><i className="blip one"/><i className="blip two"/><i className="blip three"/><span>N</span></div>; }

export default function App() {
  const [game, setGame] = useState(null);
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState('');
  const [cursor, setCursor] = useState(null);
  const [selected, setSelected] = useState(null);
  const origin = selected || cursor;
  const [preview, setPreview] = useState(null);
  const [curtain, setCurtain] = useState(false);
  const inFlight = useRef(false);
  const isPlacement = game?.phase === 'placement' && !game.handoff;

  // Conceal private UI when this tab is left. Nothing is stored in browser storage.
  useEffect(() => {
    const conceal = () => { if (document.hidden) { setCurtain(true); setPreview(null); } };
    document.addEventListener('visibilitychange', conceal);
    return () => document.removeEventListener('visibilitychange', conceal);
  }, []);

  // The server computes preview cells AND validity; React only paints its response.
  useEffect(() => {
    setPreview(null);
    if (!isPlacement || !origin || busy || curtain) return;
    const controller = new AbortController();
    const timer = setTimeout(async () => {
      try {
        const { data } = await api.post(`/games/${game.id}/preview`, { ...origin, revision: game.revision }, { signal: controller.signal });
        if (!controller.signal.aborted) setPreview({ ...data, origin });
      } catch (err) { if (!controller.signal.aborted) setError(errorMessage(err)); }
    }, 65);
    return () => { clearTimeout(timer); controller.abort(); };
  }, [origin, game?.id, game?.revision, isPlacement, busy, curtain]);

  async function run(action, body = {}) {
    if (inFlight.current) return;
    inFlight.current = true; setBusy(true); setError(''); setPreview(null);
    try {
      const result = action === 'start' ? await api.post('/games') :
        action === 'refresh' ? await api.get(`/games/${game.id}`) :
        await api.post(`/games/${game.id}/${action}`, { ...body, revision: game.revision });
      setGame(result.data); setCursor(null); setSelected(null); setCurtain(false);
    } catch (err) {
      setError(errorMessage(err));
      // A timeout may follow a successful server mutation: hide and explicitly resync.
      if (game) setCurtain(true);
    } finally { inFlight.current = false; setBusy(false); }
  }
  useEffect(() => {
    const key = event => {
      if (!isPlacement || busy || curtain || event.ctrlKey || event.metaKey || event.altKey) return;
      if (event.key.toLowerCase() === 'h') run('orientation', { orientation: 'horizontal' });
      if (event.key.toLowerCase() === 'v') run('orientation', { orientation: 'vertical' });
    };
    window.addEventListener('keydown', key);
    return () => window.removeEventListener('keydown', key);
  });
  const hover = (row, col) => setCursor({ row, col });
  const select = (row, col) => setSelected({ row, col });
  const activePreview = preview && origin && preview.origin.row === origin.row && preview.origin.col === origin.col ? preview : null;
  const obscured = game && (game.handoff || curtain);

  return <div className="app-shell">
    <header className="topbar"><a className="brand" href="#" onClick={event => { event.preventDefault(); if (game) setCurtain(true); }}><span className="brand-mark">⌖</span><span>BATTLESHIP<small>NAVAL COMMAND</small></span></a><div className="flex items-center gap-4"><span className="local-badge"><i/>LOCAL · 2 PLAYERS</span>{game && <button className="text-button" onClick={() => { setCurtain(true); setError(''); }} disabled={busy}>Hide boards</button>}</div></header>
    <main>
      {error && <div className="error-banner" role="alert">{error}<button onClick={() => { setGame(null); setError(''); setCurtain(false); }} disabled={busy}>Return home</button></div>}
      {!game ? <div className="home-layout"><section className="home-copy"><p className="eyebrow"><span/>TACTICAL NAVAL WARFARE</p><h1>Two commanders.<br/>One <em>ocean.</em></h1><p className="intro">Deploy your fleet. Read your opponent.<br/>Make every coordinate count.</p><button className="primary large" disabled={busy} onClick={() => run('start')}>{busy ? 'Establishing command…' : 'Start game'}<span>↗</span></button><div className="home-facts"><div><strong>10 × 10</strong><small>OPEN WATERS</small></div><div><strong>05</strong><small>SHIPS PER FLEET</small></div><div><strong>02</strong><small>COMMANDERS</small></div></div></section><section className="radar-panel"><div className="radar-top"><span>SECTOR 07 / NORTH ATLANTIC</span><span className="text-teal-300">● SCANNING</span></div><Radar/><div className="radar-bottom"><span>FLEET SIGNAL DETECTED</span><span>51° 30′ N / 00° 07′ W</span></div></section><div className="briefing"><span className="eyebrow">MISSION BRIEF</span><p><b>01</b> Deploy in secret</p><p><b>02</b> Pass the device</p><p><b>03</b> Sink the enemy fleet</p></div></div>
      : obscured ? <section className="center-screen"><div className="shield-icon">⌖</div><p className="eyebrow">{game.handoff ? 'SECURE HANDOFF' : 'PRIVACY SCREEN'}</p><h1>{game.handoff ? `Pass to Player ${game.currentPlayer}` : 'Boards concealed.'}</h1><p>{game.handoff ? game.message : 'Return the device to the current commander before continuing.'}</p><p className="hint">Make sure the other player looks away before revealing your fleet.</p><button className="primary large" disabled={busy} onClick={() => run(game.handoff ? 'handoff' : 'refresh')}>{busy ? 'Connecting…' : game.handoff ? `I’m Player ${game.currentPlayer} · Continue` : 'Resume command'}<span>→</span></button></section>
      : game.phase === 'finished' ? <section className="center-screen"><div className="victory-icon">★</div><p className="eyebrow">MISSION ACCOMPLISHED</p><h1>Player {game.winner}<br/><em>controls the ocean.</em></h1><p>{game.message}</p><button className="primary large" disabled={busy} onClick={() => run('reset')}>Play again<span>↻</span></button></section>
      : <>
        <div className="mission-heading"><div><p className="eyebrow">{isPlacement ? '01 / DEPLOYMENT' : '02 / ENGAGEMENT'}</p><h1>{isPlacement ? 'Position your fleet.' : 'Make your next move.'}</h1><p>{isPlacement ? 'Your formation is classified. Choose your positions wisely.' : game.message}</p></div><div className="commander"><span className="live-dot"/><div><small>ACTIVE COMMANDER</small><strong>Player {game.currentPlayer}</strong></div></div></div>
        {isPlacement ? <div className="setup-layout"><Fleet ships={game.fleet} placedCount={game.placedCount} placement/><div><div className="deployment-toolbar"><span>DEPLOYING <b>{game.fleet[game.placedCount]?.name}</b></span><div className="orientation">{['horizontal','vertical'].map(value => <button key={value} disabled={busy} aria-pressed={game.orientation === value} onClick={() => run('orientation', { orientation: value })}>{value === 'horizontal' ? '↔ Horizontal' : '↕ Vertical'}</button>)}</div></div><Board cells={game.ownBoard} title="Deployment waters" subtitle="Select an origin to preview your ship" interactive onSelect={select} onHover={hover} preview={activePreview} disabled={busy}/><div className="deploy-footer"><p aria-live="polite">{activePreview ? `${String.fromCharCode(65+origin.col)}${origin.row+1} · ${activePreview.valid ? 'Clear for deployment' : 'Invalid placement'}` : 'Choose a cell · H / V to rotate'}</p><button className="primary" disabled={busy || !selected || !activePreview?.valid} onClick={() => run('ships', selected)}>Deploy ship →</button></div></div></div>
        : <><div className="battle-layout"><Board cells={game.ownBoard} title="Your fleet" subtitle="DEFENSIVE GRID · CLASSIFIED"/><Board cells={game.enemyBoard} title="Enemy waters" subtitle="SELECT A COORDINATE TO FIRE" interactive onSelect={(row,col) => run('attacks', { row,col })} disabled={busy}/></div><div className="battle-status" role="status"><span className="live-dot"/>{busy ? 'Relaying coordinates…' : game.message}<span className="ml-auto text-slate-400">Hit: fire again · Miss: pass command</span></div></>}
        <div className="operation-footer"><span>{isPlacement ? `${game.placedCount} / 5 ships deployed` : 'Keep your fleet out of sight when passing the device.'}</span><button className="text-button" disabled={busy} onClick={() => run('reset')}>Restart operation ↻</button></div>
      </>}
    </main><footer className="site-footer"><span>BATTLESHIP / NAVAL COMMAND</span><span>STRATEGY. PRECISION. VICTORY.</span></footer>
  </div>;
}
