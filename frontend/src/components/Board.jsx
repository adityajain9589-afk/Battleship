export default function Board({ cells, title, subtitle, interactive = false, preview, onSelect, onHover, disabled }) {
  return <section className="board-panel">
    <div className="board-heading"><div><h2>{title}</h2><p>{subtitle}</p></div><span className="live-dot" /></div>
    <div className="coordinates" aria-hidden="true"><span />{'ABCDEFGHIJ'.split('').map(letter => <span key={letter}>{letter}</span>)}</div>
    <div className="board-rows">{cells.map((row, r) => <div className="board-row" key={r}>
      <span className="row-label" aria-hidden="true">{r + 1}</span>
      {row.map((cell, c) => {
        const highlighted = preview?.cells.some(p => p.row === r && p.col === c);
        const classes = `cell ${cell} ${highlighted ? (preview.valid ? 'preview-valid' : 'preview-invalid') : ''}`;
        const label = `${String.fromCharCode(65 + c)}${r + 1}, ${cell}`;
        return interactive ? <button key={c} className={classes} aria-label={label} disabled={disabled || cell === 'hit' || cell === 'miss'}
          onPointerEnter={() => onHover?.(r, c)} onFocus={() => onHover?.(r, c)} onClick={() => onSelect(r, c)}>
          <span aria-hidden="true">{cell === 'hit' ? '×' : cell === 'miss' ? '•' : ''}</span>
        </button> : <div key={c} className={classes} role="img" aria-label={label}><span aria-hidden="true">{cell === 'hit' ? '×' : cell === 'miss' ? '•' : ''}</span></div>;
      })}
    </div>)}</div>
    <div className="legend"><span><i className="ship-key" />Fleet</span><span><i className="hit-key" />Hit ×</span><span><i className="miss-key" />Miss •</span></div>
  </section>;
}
