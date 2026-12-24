import {convert, isPSIN} from './convert.js'
import {Pso, LIMIT, check} from './pso.js'
import {slots, makeHeader, metadata, validTitle} from './output.js'
import {decryptECB, parseKey} from './aes.js'

export function toolbox(input, template, index, stamp) {
  const pcKey = parseKey('46ed8d3f9435e4ec122cb2e2af97c57e4c5a8c3092c7844e11c686ff41df410f')
  const xKey = parseKey('66c0d69ece49ca457622b5858f29acb03cbffb0b76143723a1c263a62ae968ec')
  check(slots[index] && input.length > 264 && input.length <= LIMIT, 'Invalid slot or length')
  const source = isPSIN(input.subarray(264)) ? input.subarray(264) : input
  const title = metadata(source).manual
  const label = validTitle(title) ? title : 'Imported story - ' + stamp
  const {save} = convert({pcSave:source, template, pcKey, xKey})
  new Pso(decryptECB(save, xKey))
  const header = makeHeader(slots[index], label)
  return {save, header}
}
