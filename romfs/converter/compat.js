import {Pso, PED, LIMIT, align, check, checksum, view} from './pso.js'

// The TU27 starter save declares this ped array but omits its element schema
// when empty. Only recover this particular observed fixed-width layout; do not
// import arbitrary PC structures (especially ones containing pointers).
const FIELD = 0x23f350b7, ELEMENT = 0xc4af069d
const EXPECTED = [
  [0x5603bf56, 10, 0], [0x3cba3fe6, 8, 16],
  [0x24fe06f6, 6, 24], [0xa411571c, 6, 28],
  [0xef3665c9, 2, 32], [0xa027f0b6, 2, 33],
  [0xbe14289f, 2, 34], [0x967d74d0, 2, 35],
  [0x7d25b381, 7, 36], [0x612189ea, 2, 40],
  [0x1a8709d0, 6, 44]
]

function isPedArray(m) {
  if (m?.type !== 13 || m.sub !== 0) return false
  const e = m.members[m.ref & 65535]
  return e?.type === 12 && e.sub === 0 && e.ref === ELEMENT
}

function schemaEntry(schema, hash) {
  const d = view(schema), n = d.getUint32(8)
  for (let i = 0; i < n; i++) {
    if (d.getUint32(12+i*8) !== hash) continue
    const start = d.getUint32(16+i*8)
    const end = i+1 < n ? d.getUint32(24+i*8) : d.byteLength
    return {i, bytes: schema.subarray(start, end)}
  }
  return null
}

export function restorePedArraySchema(pc, xbox) {
  if (xbox.types.has(ELEMENT) || !pc.types.has(ELEMENT)) return xbox
  if (!isPedArray(pc.types.get(PED)?.fields.get(FIELD)) ||
      !isPedArray(xbox.types.get(PED)?.fields.get(FIELD)) ||
      !pc.blocks.has(PED)) return xbox
  const {at} = pc.field(PED, FIELD)
  if (pc.d.getUint16(at+pc.word) === 0) return xbox
  if (xbox.blocks.has(PED)) {
    const target = xbox.field(PED, FIELD)
    check(xbox.d.getUint16(target.at+xbox.word) === 0,
      'Nonempty TU27 ped array has no element schema')
  }

  const t = pc.type(ELEMENT)
  check(t.size === 48 && t.members.length === EXPECTED.length &&
    EXPECTED.every(([hash,type,offset], i) => {
      const m = t.members[i]
      return m.hash === hash && m.type === type && m.offset === offset &&
        m.sub === 0 && m.ref === 0
    }), 'Unrecognized ped array element layout')
  // Validate source pointer/count before using its schema.
  const {ptr} = pc.array(at, t.size)
  check(ptr?.hash === ELEMENT, 'Invalid ped array block')

  const sourceSchema = pc.chunks.get('PSCH'), sourceSig = pc.chunks.get('PSIG')
  const old = xbox.chunks.get('PSCH'), oldSig = xbox.chunks.get('PSIG')
  const d = view(old), n = d.getUint32(8), indexEnd = 12+n*8
  const entry = schemaEntry(sourceSchema, ELEMENT)
  check(entry && entry.bytes.length === 12+EXPECTED.length*12 &&
    n < 65535 && !schemaEntry(old, ELEMENT), 'Invalid ped array schema')
  const eh = view(entry.bytes)
  check(eh.getUint8(0) === 0 && (eh.getUint8(1) === 0 || eh.getUint8(1) === 2) &&
    eh.getUint32(8) === 0, 'Invalid ped array schema header')
  // PSIG contains one 32-bit signature per PSCH entry, in the same order.
  check(sourceSig?.length === 8+view(sourceSchema).getUint32(8)*4 &&
    oldSig?.length === 8+n*4, 'Invalid PSIG for ped array')
  const signature = view(sourceSig).getUint32(8+entry.i*4)
  check(signature === 0x7ddee237, 'Unrecognized ped array schema signature')

  // Append the known pointer-free structure and keep all TU27 records and
  // signatures intact. The original source PSCH and template remain unchanged.
  const schema = new Uint8Array(old.length+8+entry.bytes.length), s = view(schema)
  schema.set(old.subarray(0,indexEnd))
  s.setUint32(4,schema.length)
  s.setUint32(8,n+1)
  for (let i = 0; i < n; i++) s.setUint32(16+i*8,d.getUint32(16+i*8)+8)
  s.setUint32(indexEnd,ELEMENT)
  s.setUint32(indexEnd+4,old.length+8)
  schema.set(old.subarray(indexEnd),indexEnd+8)
  schema.set(entry.bytes,old.length+8)

  const sig = new Uint8Array(oldSig.length+4), sd = view(sig)
  sig.set(oldSig)
  sd.setUint32(4,sig.length)
  sd.setUint32(oldSig.length,signature)

  const chunks = [xbox.chunks.get('PSIN'), xbox.chunks.get('PMAP'),
    schema, sig, xbox.chunks.get('CHKS')]
  const length = chunks.reduce((n, c) => n+c.length, 0)
  check(align(length) <= LIMIT, 'Expanded template too large')
  const bytes = new Uint8Array(align(length))
  let pos = 0
  for (const c of chunks) { bytes.set(c,pos); pos += c.length }
  checksum(bytes,length-20,true)
  return new Pso(bytes)
}
