const { IPC } = BareKit

console.log('JS is running')

setTimeout(() => {
  IPC.write(Buffer.from('Hello from Bare JS!'))
}, 500)
