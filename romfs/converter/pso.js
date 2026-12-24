export const ROOT = 0x27445ed6, SCRIPT = 0x06ed53bb, PC_SCRIPT = 0x77714d97, PC_ENHANCED_SCRIPT = 0xb08f5ce3
export const SV = 0x660fb7c3, PED = 0x8e1147ae
export const LIMIT = 16 * 1024 * 1024
export const view = a => new DataView(a.buffer, a.byteOffset, a.byteLength)
export const ascii = s => new TextEncoder().encode(s)
export const align = n => Math.ceil(n / 16) * 16
export const hex = n => n.toString(16).padStart(8, '0')
export function check(ok, message = 'Invalid PSO') {
  if (!ok) throw Error(message)
}

export function joaatSigned(bytes, seed = 0x3fac7125) {
  let h = seed
  for (const b of bytes) {
    h = (h + ((b << 24) >> 24)) | 0
    h += h << 10
    h ^= h >>> 6
  }
  h += h << 3
  h ^= h >>> 11
  return (h + (h << 15)) >>> 0
}

// CHKS covers itself with length and hash zeroed, excluding any AES padding.
export function checksum(bytes, offset, write = false) {
  const d = view(bytes), end = offset + 20
  const copy = new Uint8Array(bytes.subarray(0, end))
  copy.fill(0, offset+8, offset+16)
  const hash = joaatSigned(copy)
  if (write) {
    d.setUint32(offset+8, end)
    d.setUint32(offset+12, hash)
  } else {
    check(d.getUint32(offset+8) === end && d.getUint32(offset+12) === hash, 'CHKS mismatch')
  }
  return hash
}

export class Pso {
  constructor(bytes, pc = false) {
    check(bytes instanceof Uint8Array && bytes.length <= LIMIT)
    this.bytes = bytes
    this.d = view(bytes)
    this.word = pc ? 8 : 4
    this.chunks = new Map()
    this.blocks = new Map()
    this.ids = [null]
    this.types = new Map()
    let offset = 0
    for (const tag of ['PSIN','PMAP','PSCH','PSIG','CHKS']) {
      const name = String.fromCharCode(...bytes.subarray(offset, offset+4))
      if (tag === 'PSIG' && name === 'CHKS') continue
      check(name === tag && offset+8 <= bytes.length, 'Missing ' + tag)
      const size = this.u32(offset+4)
      check(size >= 8 && offset+size <= bytes.length, 'Invalid ' + tag)
      this.chunks.set(tag, bytes.subarray(offset, offset+size))
      if (tag === 'CHKS') {
        check(size === 20 && bytes.length <= align(offset+20), 'Invalid CHKS')
        this.end = offset
        this.hash = checksum(bytes, offset)
      }
      offset += size
    }
    this.readMap(view(this.chunks.get('PMAP')))
    this.readSchema(view(this.chunks.get('PSCH')))
    check(this.root?.hash === ROOT && this.root.size === this.type(ROOT).size, 'Invalid GTA V root')
  }

  u32(offset) { return this.d.getUint32(offset) }

  readMap(d) {
    const count = d.getUint16(12)
    check(count <= 4095 && d.byteLength === 16 + count*16, 'Invalid PMAP')
    for (let i = 16; i < d.byteLength; i += 16) {
      const hash = d.getUint32(i), at = d.getUint32(i+4), size = d.getUint32(i+12)
      check(at >= 16 && at + size <= this.chunks.get('PSIN').length, 'PMAP bounds')
      check(!this.blocks.has(hash), 'Duplicate PMAP block')
      const block = {hash, at, size}
      this.ids.push(block)
      this.blocks.set(hash, block)
    }
    this.root = this.ids[d.getUint32(8)]
  }

  readSchema(d) {
    const count = d.getUint32(8)
    check(count <= 65535 && 12 + count*8 <= d.byteLength, 'Invalid PSCH')
    const seen = new Set()
    for (let i = 0; i < count; i++) {
      const hash = d.getUint32(12+i*8), start = d.getUint32(16+i*8)
      const end = i+1 < count ? d.getUint32(24+i*8) : d.byteLength
      check(!seen.has(hash), 'Duplicate PSCH entry')
      seen.add(hash)
      check(start >= 12+count*8 && start < end && end <= d.byteLength, 'PSCH bounds')
      if (d.getUint8(start)) continue // enum
      const n = d.getUint16(start+2), size = d.getUint32(start+4)
      const header = end - start - n*12
      check((header === 8 || header === 12) && size <= LIMIT, 'Invalid PSCH structure')
      const members = [], fields = new Map()
      for (let j = start+header; j < end; j += 12) {
        const flags = d.getUint8(j+5)
        const field = {
          hash: d.getUint32(j), type: d.getUint8(j+4), sub: flags & 63,
          offset: ((flags >>> 6) << 16) + d.getUint16(j+6), ref: d.getUint32(j+8),
          owner: hash, members
        }
        members.push(field)
        if (field.hash !== 0x100) {
          check(!fields.has(field.hash), 'Duplicate PSCH field')
          fields.set(field.hash, field)
        }
      }
      this.types.set(hash, {hash, size, fields, members})
    }
    for (const type of this.types.values()) {
      for (const m of type.fields.values()) {
        check(m.offset + this.size(m) <= type.size, 'PSCH field bounds')
      }
    }
  }

  type(hash) {
    const type = this.types.get(hash)
    check(type, 'Missing structure ' + hex(hash))
    return type
  }

  size(m, depth = 0) {
    check(m && depth < 16, 'Invalid PSCH element')
    const {type, sub, ref} = m
    // PSO Vector3 is padded to 16 bytes; Vector4 is also 16 bytes.
    if (type <= 10) return [1,1,1,2,2,4,4,4,8,16,16][type]
    if (type === 14 || (type === 11 && sub === 7)) return 4
    if (type === 11 && !sub) return ref >>> 16
    if (type === 12 && !sub) return this.type(ref).size
    if (type === 12 && sub === 4) return this.word
    if (type === 13 && !sub) return this.word * 2
    if (type === 13 && (sub === 1 || sub === 4)) {
      return (ref >>> 16) * this.size(m.members[ref & 65535], depth+1)
    }
    if (type === 16 && sub === 1) return this.word * 3
    throw Error(`Unsupported PSCH field ${hex(m.hash)} (owner ${hex(m.owner)}, type ${type}, sub ${sub}, offset ${m.offset}, ref ${hex(ref)})`)
  }

  pointer(at, size = 0) {
    const raw = this.u32(at)
    if (!raw && !size) return null
    const block = this.ids[raw & 4095], delta = raw >>> 12
    check(block && delta + size <= block.size, 'PMAP pointer bounds')
    return {hash: block.hash, at: block.at + delta, available: block.size - delta}
  }

  array(at, stride) {
    const count = this.d.getUint16(at + this.word)
    const ptr = this.pointer(at, count * stride)
    return {count, ptr}
  }

  // Follow inline structures by field hash. Never infer a field from its neighbors.
  field(hash, ...path) {
    const block = this.blocks.get(hash)
    check(block && block.size >= this.type(hash).size, 'Missing block ' + hex(hash))
    let at = block.at, m
    for (const name of path) {
      if (m) check(m.type === 12 && m.sub === 0)
      m = this.type(hash).fields.get(name)
      check(m, 'Missing field ' + hex(name))
      at += m.offset
      hash = m.ref
    }
    return {at, m, size: this.size(m)}
  }

  fog() {
    const {at, m} = this.field(SV, 0xdb865a86)
    check(m.type === 13 && !m.sub && this.size(m.members[m.ref & 65535]) === 1)
    const {ptr, count} = this.array(at, 1)
    check(count === 128*128, 'Invalid fog map')
    return this.bytes.subarray(ptr.at, ptr.at+count)
  }
}
