const { IPC } = BareKit
const EventEmitter = require('bare-events')

const ee = new EventEmitter()
ee.on('test', (msg) => IPC.write(Buffer.from('event: ' + msg)))
ee.emit('test', 'hello from bare-events')
