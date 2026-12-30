// Okno s hrou: ta ista stranka ako v prehliadaci, vsetko je pribalene, internet netreba.
const {app, BrowserWindow, Menu} = require('electron');
const path = require('path');

if (!app.requestSingleInstanceLock()) app.quit();

app.whenReady().then(() => {
  const mac = process.platform === 'darwin';
  Menu.setApplicationMenu(Menu.buildFromTemplate([
    ...(mac ? [{label: app.name, submenu: [{role: 'hide', label: 'Skryť hru'}, {type: 'separator'}, {role: 'quit', label: 'Ukončiť hru'}]}] : []),
    {label: 'Upraviť', submenu: [{role: 'cut', label: 'Vystrihnúť'}, {role: 'copy', label: 'Kopírovať'}, {role: 'paste', label: 'Vložiť'}, {role: 'selectAll', label: 'Označiť všetko'}]},
    {label: 'Zobraziť', submenu: [{role: 'togglefullscreen', label: 'Celá obrazovka'}, {role: 'zoomIn', label: 'Väčšie písmo'}, {role: 'zoomOut', label: 'Menšie písmo'}, {role: 'resetZoom', label: 'Pôvodná veľkosť'}]},
  ]));
  const win = new BrowserWindow({
    width: 1360, height: 860, minWidth: 400, minHeight: 600, backgroundColor: '#8fcfff', title: 'Správca panelákového domu',
    webPreferences: {contextIsolation: true, sandbox: true, nodeIntegration: false, spellcheck: false},
  });
  win.webContents.setWindowOpenHandler(() => ({action: 'deny'}));
  win.webContents.on('will-navigate', e => e.preventDefault());
  win.loadFile(path.join(__dirname, 'index.html'));
  app.on('second-instance', () => { if (win.isMinimized()) win.restore(); win.focus(); });
});
app.on('window-all-closed', () => app.quit());
