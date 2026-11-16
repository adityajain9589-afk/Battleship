export default function Fleet({ ships, placedCount, placement }) {
  return <aside className="fleet-panel"><p className="eyebrow">FLEET MANIFEST</p><h2>{placement ? 'Five ships. Your strategy.' : 'Your naval forces'}</h2>
    <div className="fleet-list">{ships.map((ship, index) => <div className={`fleet-item ${placement && index === placedCount ? 'active' : ''}`} key={ship.name}>
      <div><strong>{ship.name}</strong><small>{ship.size} cells · {ship.sunk ? 'Sunk' : ship.placed ? 'Deployed' : index === placedCount ? 'Up next' : 'Awaiting orders'}</small></div>
      <div className="ship-segments" aria-hidden="true">{Array.from({ length: ship.size }, (_, i) => <i className={ship.placed ? 'deployed' : ''} key={i} />)}</div>
    </div>)}</div>
    <p className="hint">{placement ? 'Ships may touch, but cannot overlap. Find an origin on the grid, then confirm your deployment.' : 'A hit keeps your turn. A miss passes command to your opponent.'}</p>
  </aside>;
}
