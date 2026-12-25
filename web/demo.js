const state = document.querySelector('#state')
document.querySelector('#reset').onclick = () => location.reload()

async function boot() {
  // Keep the full ANSI byte stream, including cursor moves after the last LF.
  const bytes = []
  const app = await createTxtr({
    preRun: [module => module.FS.init(null, byte => {
      if (byte != null) bytes.push(byte)
    })]
  })
  const hex = rgb => '#' + rgb.toString(16).padStart(6, '0')
  const background = hex(app._web_background())
  const foreground = hex(app._web_foreground())
  const cursor = hex(app._web_accent())
  const screen = document.querySelector('#screen')
  screen.style.setProperty('--terminal-bg', background)
  screen.style.setProperty('--terminal-accent', cursor)
  const terminal = new Terminal({
    cols: 92, rows: 30, scrollback: 0, fontSize: 15,
    fontFamily: 'Consolas, "Liberation Mono", monospace',
    theme: { background, foreground, cursor, cursorAccent: background },
    convertEol: true
  })
  terminal.open(document.querySelector('#terminal'))

  const decoder = new TextDecoder()
  function paint() {
    // The native status bar uses a Powerline glyph absent from most web fonts.
    if (bytes.length) terminal.write(decoder.decode(Uint8Array.from(bytes)).replaceAll('\ue0b0', '▶'))
    bytes.length = 0
  }

  app.FS.writeFile('output.txt', '\nHello, txtr!\ni to insert\nEsc to finish\n')
  if (app._web_start() !== 0) throw new Error("Could not open sample")
  paint()
  let running = true
  const keys = { Enter: 10, Escape: 27, Backspace: 127 }
  // Only send individual keyboard commands. Pasting text in normal mode
  // must never accidentally run commands such as D, R or q.
  terminal.attachCustomKeyEventHandler(event => {
    if (!running || event.type !== 'keydown' || event.isComposing ||
        event.altKey || event.metaKey || event.ctrlKey) return false
    const code = keys[event.key] ?? (/^[ -~]$/.test(event.key) ? event.key.charCodeAt(0) : null)
    if (code == null) return false
    event.preventDefault()
    if (!app._editor_key(code)) {
      running = false
      app._terminal_cleanup()
      terminal.blur()
      state.textContent = 'Editor closed. Choose Reset demo to start again.'
    }
    paint()
    return false
  })
  state.textContent = 'Ready · Click the terminal to focus the editor.'
  terminal.focus()
}

boot().catch(error => {
  state.textContent = 'Could not start txtr. Serve the demo over HTTP and reload.'
  console.error(error)
})
