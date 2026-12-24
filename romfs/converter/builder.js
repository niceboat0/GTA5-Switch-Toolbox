import {ROOT, SCRIPT, PC_SCRIPT, PC_ENHANCED_SCRIPT, SV, PED, LIMIT, align, ascii, check, checksum, hex, view} from './pso.js'
import {restorePedArraySchema} from './compat.js'

const sections = new Set([0xb71ac8fb, 0x9eb34864])
const keep = new Map([
  [SV, new Set([0x8a36810a, 0xbe1db156])],
  [PED, new Set([0x656eda8a, 0xfc28649d])],
  [SCRIPT, new Set([0x2f9ee305])]
])

function layout(pso, field) {
  const key = field.members[field.ref >>> 16], value = field.members[field.ref & 65535]
  const offset = pso.size(key)
  return {key, value, offset, stride: (offset + pso.size(value) + 3) & ~3}
}

function putArray(bytes, offset, ptr, count) {
  const d = view(bytes)
  d.setUint32(offset, ptr)
  d.setUint16(offset+4, count)
  d.setUint16(offset+6, count)
}

// Each allocation has its own backing store, so recursion cannot invalidate a view.
class Builder {
  constructor(pc, xbox) {
    this.pc = pc
    this.x = xbox
    this.pools = new Map()
    this.total = 0
    this.budget = 2_000_000
    this.stats = {fields: 0, arrays: 0, maps: 0, structs: 0, filtered: 0, defaults: 0}
    this.mapTypes = new Map()
    this.mods = new Set()
    for (const {hash, at, size} of xbox.blocks.values()) {
      this.pool(hash)
      const type = xbox.types.get(hash)
      if (!type?.size) continue
      for (let i = 0; i + type.size <= size; i += type.size) this.scan(type, at+i)
    }
  }

  scan(type, at, depth = 0) {
    check(depth < 64 && --this.budget > 0, 'Template too complex')
    for (const m of type.fields.values()) {
      check(--this.budget > 0, 'Template too complex')
      const pos = at + m.offset
      if (m.type === 12 && !m.sub) this.scan(this.x.type(m.ref), pos, depth+1)
      if (m.type !== 16) continue
      const {stride} = layout(this.x, m)
      const {ptr, count} = this.x.array(pos+4, stride)
      if (!ptr) continue
      this.mapTypes.set(m, ptr.hash)
      if (ptr.hash === 0x102) {
        this.budget -= count
        check(this.budget > 0 && stride >= 4, 'Invalid vehicle map')
        for (let i = 0; i < count; i++) this.mods.add(this.x.u32(ptr.at + i*stride))
      }
    }
  }

  pool(hash) {
    if (!this.pools.has(hash)) {
      check(this.pools.size < 4095, 'Too many PMAP blocks')
      this.pools.set(hash, {hash, id: this.pools.size+1, parts: [], size: 0})
    }
    return this.pools.get(hash)
  }

  alloc(hash, size) {
    const pool = this.pool(hash)
    this.total += size
    check(pool.size <= 0xfffff && this.total <= LIMIT, 'PMAP overflow')
    const ptr = ((pool.size << 12) | pool.id) >>> 0
    const bytes = new Uint8Array(size)
    pool.parts.push(bytes)
    pool.size += size
    return {ptr, bytes}
  }

  structure(src, srcHash, at, hash, template, out, depth) {
    check(depth < 64 && --this.budget > 0, 'PSO too complex')
    const from = src.type(srcHash), to = this.x.type(hash)
    this.stats.structs++
    if (template != null) out.set(this.x.bytes.subarray(template, template+to.size))
    for (const m of to.fields.values()) {
      check(--this.budget > 0, 'PSO too complex')
      const original = from.fields.get(m.hash)
      const base = template == null ? null : template + m.offset
      const dst = out.subarray(m.offset, m.offset + this.x.size(m))
      if (keep.get(hash)?.has(m.hash)) continue
      if (!original || (hash === ROOT && sections.has(m.hash))) {
        this.stats.defaults++
        // Re-allocate referenced data even for a field copied from the template.
        if (base != null) this.member(this.x, m, base, m, base, dst, depth)
      } else {
        this.member(src, original, at+original.offset, m, base, dst, depth)
      }
    }
  }

  member(src, p, at, x, template, out, depth) {
    check(--this.budget > 0 && depth < 64, 'PSO too complex')
    check(p.type === x.type, 'PSCH field type mismatch')
    if (x.type === 13) return this.array(src, p, at, x, template, out, depth)
    if (x.type === 16) return this.map(src, p, at, x, template, out, depth)
    if (x.type === 12) {
      check(p.sub === x.sub, 'Incompatible PSCH reference')
      if (x.sub === 4) return this.pointer(src, p, at, template, out, depth)
      return this.structure(src, p.ref, at, x.ref, template, out, depth+1)
    }
    this.stats.fields++
    let size = src.size(p)
    if (x.type === 11 && !x.sub && src !== this.x) {
      check(!p.sub && out.length > 0, 'Invalid PSCH string')
      out.fill(0)
      size = Math.min(out.length-1, size)
    } else check(size === out.length, 'Incompatible scalar')
    out.set(src.bytes.subarray(at, at+size))
  }

  pointer(src, field, at, template, out, depth) {
    let target = src.pointer(at)
    if (!target) return view(out).setUint32(0, 0)
    const original = template == null ? null : this.x.pointer(template)
    let hash = original?.hash ?? target.hash, base = original?.at
    if (src === this.pc) {
      if (target.hash === 0x77714c97) {
        check(target.available >= 8)
        target = src.pointer(target.at)
        check(target?.hash === PC_SCRIPT, 'Invalid script wrapper')
      }
      if (field.owner === 0x06ed52bb && target.hash === SCRIPT) {
        const block = src.blocks.get(PC_SCRIPT) ?? src.blocks.get(PC_ENHANCED_SCRIPT)
        check(block, 'Missing PC script data')
        target = {...block, available: block.size}
      }
      if (target.hash === PC_SCRIPT || target.hash === PC_ENHANCED_SCRIPT) {
        hash = SCRIPT
        base = this.x.blocks.get(SCRIPT)?.at
        check(base, 'Missing TU27 script data')
      }
    }
    const size = this.x.type(hash).size
    check(target.available >= src.type(target.hash).size && (!original || original.available >= size))
    const next = this.alloc(hash, size)
    this.structure(src, target.hash, target.at, hash, base, next.bytes, depth+1)
    view(out).setUint32(0, next.ptr)
  }

  array(src, p, at, x, template, out, depth) {
    this.stats.arrays++
    // An empty atArray may refer to a type omitted from this save's schema.
    if (!x.sub && !p.sub && !src.d.getUint16(at + src.word)) return putArray(out, 0, 0, 0)
    const a = p.members[p.ref & 65535], b = x.members[x.ref & 65535]
    if (b.type === 12 && !b.sub && !this.x.types.has(b.ref)) {
      const n = !x.sub ? src.d.getUint16(at + src.word) : (x.ref >>> 16)
      throw Error(`Missing structure ${hex(b.ref)} (owner ${hex(x.owner)}, field ${hex(x.hash)}, count ${n})`)
    }
    const step = src.size(a), stride = this.x.size(b)
    check(step && stride && !!p.sub === !!x.sub, 'Invalid atArray')
    let count = Math.min(p.ref >>> 16, x.ref >>> 16)
    if (!x.sub) {
      const arr = src.array(at, step)
      count = arr.count
      const original = template == null ? null : this.x.pointer(template)
      const hash = original?.hash ?? (b.type === 12 && !b.sub ? b.ref : b.type)
      const next = this.alloc(hash, count * stride)
      putArray(out, 0, next.ptr, count)
      at = arr.ptr.at
      out = next.bytes
    }
    for (let i = 0; i < count; i++) {
      const pos = at+i*step
      this.member(src, a, pos, b, src === this.x ? pos : null,
        out.subarray(i*stride, (i+1)*stride), depth+1)
    }
  }

  map(src, p, at, x, template, out, depth) {
    this.stats.maps++
    const a = layout(src, p), b = layout(this.x, x)
    const {ptr, count} = src.array(at+src.word, a.stride)
    const original = template == null ? null : this.x.pointer(template+4)
    const hash = this.mapTypes.get(x) ?? original?.hash ?? ptr?.hash ?? 0x102
    this.budget -= count
    check(this.budget > 0 && a.stride && b.stride, 'Invalid binary map')
    const entries = []
    for (let i = 0; i < count; i++) {
      const pos = ptr.at+i*a.stride
      if (hash === 0x102 && !this.mods.has(src.u32(pos))) this.stats.filtered++
      else entries.push(pos)
    }
    const next = this.alloc(hash, entries.length*b.stride)
    view(out).setUint32(0, src === this.x ? src.u32(at) : src.bytes[at] << 24)
    putArray(out, 4, next.ptr, entries.length)
    entries.forEach((pos, i) => {
      const start = i*b.stride
      for (const key of ['key','value']) {
        const source = pos + (key === 'key' ? 0 : a.offset)
        const dest = start + (key === 'key' ? 0 : b.offset)
        this.member(src, a[key], source, b[key], src === this.x ? source : null,
          next.bytes.subarray(dest, dest+this.x.size(b[key])), depth+1)
      }
    })
  }

  build() {
    const root = this.alloc(ROOT, this.x.root.size)
    this.structure(this.pc, ROOT, this.pc.root.at, ROOT, this.x.root.at, root.bytes, 0)
    const blocks = [...this.pools.values()]
    const psin = 16 + blocks.reduce((n, pool) => n+align(pool.size), 0)
    const pmap = 16 + 16*blocks.length
    const schema = this.x.chunks.get('PSCH'), sig = this.x.chunks.get('PSIG')
    check(sig, 'Missing TU27 PSIG')
    const end = psin+pmap+schema.length+sig.length
    const result = new Uint8Array(align(end+20)), d = view(result)
    result.fill(0x70, 0, psin)
    result.set(ascii('PSIN'))
    d.setUint32(4, psin)
    result.set(ascii('PMAP'), psin)
    d.setUint32(psin+4, pmap)
    d.setUint32(psin+8, root.ptr)
    d.setUint16(psin+12, blocks.length)
    d.setUint16(psin+14, 0x7070)
    let at = 16
    for (const pool of blocks) {
      const entry = psin + pool.id*16
      d.setUint32(entry, pool.hash)
      d.setUint32(entry+4, at)
      d.setUint32(entry+12, pool.size)
      for (const bytes of pool.parts) {
        result.set(bytes, at)
        at += bytes.length
      }
      at = align(at)
    }
    result.set(schema, psin+pmap)
    result.set(sig, psin+pmap+schema.length)
    result.set(ascii('CHKS'), end)
    d.setUint32(end+4, 20)
    result.set(ascii('xppp'), end+16)
    checksum(result, end, true)
    return result
  }
}

export function rebuild(pc, xbox) {
  const builder = new Builder(pc, restorePedArraySchema(pc, xbox))
  return {bytes: builder.build(), stats: builder.stats}
}
