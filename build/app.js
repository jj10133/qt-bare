const { IPC } = BareKit

console.log('JS is running')

setTimeout(() => {
  console.log('JS writing to IPC')
  IPC.write(Buffer.from('Hello from Bare JS!'))
}, 500)
