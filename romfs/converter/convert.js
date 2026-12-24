import {decryptECB, encryptECB} from './aes.js'
import {Pso, ROOT, SV, PED, SCRIPT, PC_SCRIPT, PC_ENHANCED_SCRIPT, LIMIT, align, check, checksum, ascii} from './pso.js'
import {rebuild} from './builder.js'

export function tiledOffset(x, y, width = 128, pitch = 1) {
  const bits = Math.log2(pitch)
  const macro = ((x >>> 5) + (y >>> 5) * Math.ceil(width/32)) << (bits+7)
  const micro = ((x & 7) + ((y & 6) << 2)) << bits
  const a = macro + ((micro & ~15) << 1) + (micro & 15) + ((y & 8) << (3+bits)) + ((y & 1) << 4)
  const bank = (((y & 8) >>> 2) + (x >>> 3)) & 3
  return (((a & ~511) << 3) | ((a & 448) << 2) | (a & 63) | ((y & 16) << 7) | (bank << 6)) >>> bits
}

export function tile(bytes, reverse = false) {
  check(bytes.length === 16384, 'Invalid fog map')
  const out = new Uint8Array(bytes.length)
  for (let i = 0; i < bytes.length; i++) {
    const dest = tiledOffset(i & 127, i >>> 7)
    if (reverse) out[i] = bytes[dest]
    else out[dest] = bytes[i]
  }
  return out
}

const models = [0x0d7114c9, 0x9b22dbaf, 0x9b810fa2]
const homes = [
  [-813.603, 179.474, 71.153, 110],
  [-28.221, -1454.437, 30.916, 274.348],
  [-1771.802, 794.432, 138.421, 128.995]
]
const invalid = xyz => !xyz.every(Number.isFinite) || xyz.every(n => n === 0) || xyz[2] > 300

function cleanContacts(file) {
  const {at, size} = file.field(SCRIPT, 0x5da687e4)
  const bytes = file.bytes.subarray(at, at+size)
  const old = ascii('CELL_MP_A14PIC'), replacement = ascii('CELL_MP_329')
  let count = 0
  for (let i = 0; i+old.length < size; i++) {
    if (bytes[i] !== old[0] || bytes[i+old.length] !== 0) continue
    if (old.every((n,j) => bytes[i+j] === n)) {
      bytes.fill(0, i, i+old.length)
      bytes.set(replacement, i)
      count++
    }
  }
  return count
}

const EMAIL = 0xc4fde8f6
const EMAIL_INBOXES = 0x336afbb9
const EMAIL_DYNAMIC = 0x7a636668
const EMAIL_STATIC = 0x965bd1c3
const EMAIL_STATIC_115 = 0x2bb37008
const EMAIL_THREAD_MSGS = 0xbc33da86
const EMAIL_THREAD_MSG0 = 0x0d40abe6
const EMAIL_DYN_ID = 0x5f78e65a
const EMAIL_CHARS = [0x4861bd2a, 0x33cb8e8e, 0x75ad957d]
const EMAIL_COUNT = 0x634952da
const EMAIL_ARRAYS = [
  0xb095ed72, // message index within thread
  0x7ec809d7, // thread id
  0xcc37a4b9, // response flags
  0x9a32c0ac, // extra data
  0x108cad66, // read flag
  0xdecac9e3  // is dynamic thread
]

// Fix PC->TU27 email schema mismatches in CScriptSaveData:
// 1. PC has 122 static threads (0..121) while Xbox 360 TU27 only has 116 (0..115).
// 2. Dynamic thread IDs are monotonic (EMIDGENRT), so match against stored .f_1 IDs, not array length.
// 3. TU27 EMS_115 maps to runtime message 250 (saved as id + 1 = 251); PC stores 271 (runtime 270, OOB in TU27).
export function sanitizeEmailInbox(file) {
  const {d} = file
  const staticCount = file.type(file.field(SCRIPT, EMAIL, EMAIL_STATIC).m.ref).fields.size
  const dynField = file.field(SCRIPT, EMAIL, EMAIL_DYNAMIC)
  const dynIds = new Set()
  for (const dm of file.type(dynField.m.ref).fields.values()) {
    const idField = file.type(dm.ref).fields.get(EMAIL_DYN_ID)
    if (!idField) continue
    const id = d.getInt32(dynField.at + dm.offset + idField.offset)
    if (id > 0) dynIds.add(id)
  }
  let removed = 0
  const ems115Msg0 = file.field(SCRIPT, EMAIL, EMAIL_STATIC, EMAIL_STATIC_115, EMAIL_THREAD_MSGS, EMAIL_THREAD_MSG0).at
  if (d.getInt32(ems115Msg0) === 271) {
    d.setInt32(ems115Msg0, 251)
    removed++
  }
  for (const ch of EMAIL_CHARS) {
    const countAt = file.field(SCRIPT, EMAIL, EMAIL_INBOXES, ch, EMAIL_COUNT).at
    const count = d.getInt32(countAt)
    if (count <= 0) continue
    const arrays = EMAIL_ARRAYS.map(hash => {
      const {at, size} = file.field(SCRIPT, EMAIL, EMAIL_INBOXES, ch, hash)
      const cap = d.getInt32(at)
      check(cap === 16 && size >= 4 + cap * 4, 'Unexpected email inbox array layout')
      return at + 4
    })
    const cap = 16
    const n = Math.min(count, cap)
    const start = count > cap ? count % cap : 0
    const kept = []
    let dropped = 0
    for (let k = 0; k < n; k++) {
      const slot = (start + k) % cap
      const vals = arrays.map(base => d.getInt32(base + slot * 4))
      const threadId = vals[1]
      const isDynamic = vals[5]
      const valid = isDynamic
        ? dynIds.has(threadId)
        : threadId >= 0 && threadId < staticCount
      if (valid) kept.push(vals)
      else dropped++
    }
    if (!dropped) continue
    for (let a = 0; a < arrays.length; a++) {
      for (let i = 0; i < cap; i++) {
        d.setInt32(arrays[a] + i * 4, i < kept.length ? kept[i][a] : 0)
      }
    }
    d.setInt32(countAt, kept.length)
    removed += dropped
  }
  return removed
}

export function sanitize(file, {clean = true} = {}) {
  const {d} = file
  const pos = (min, ...path) => {
    const f = file.field(...path)
    check(f.size >= min, 'Incompatible TU27 field')
    return f.at
  }
  const script = (...path) => pos(4, SCRIPT, ...path)
  const state = id => script(0x622852c8, id)
  // Script vectors are nested structures of individual float fields.
  const floats = (path, count) => {
    const {at, m} = file.field(SCRIPT, ...path)
    check(m.type === 12 && !m.sub)
    const fields = [...file.type(m.ref).fields.values()].sort((a,b) => a.offset-b.offset)
    check(fields.length >= count && fields.slice(0,count).every(f => f.type === 7))
    return fields.slice(0,count).map(f => at+f.offset)
  }
  const coords = floats([0x622852c8,0x821daf29], 9)
  const heading = floats([0x622852c8,0xa19e1606], 3)
  const velocity = floats([0x622852c8,0xe19673f0], 9)
  const house = floats([0x5839924f], 4)
  const active = models.indexOf(file.u32(pos(4, PED, 0x55f7497a)))
  const sv = pos(12, SV, 0x3bfbbda9), ped = pos(12, PED, 0x0c928991)
  const ground = [0,4,8].map(delta => d.getFloat32(sv+delta))
  const angle = d.getFloat32(pos(4, SV, 0x9637b599))
  const air = pos(1, PED, 0x179fa3f6)
  const bad = models.map((_,i) => invalid(coords.slice(i*3,i*3+3).map(o => d.getFloat32(o))))
  const repair = !!d.getUint8(air) || Math.abs(d.getFloat32(ped+8)-ground[2]) > 20 ||
    bad.some(Boolean) || !file.u32(state(0xa67e710f))
  const contacts = clean ? cleanContacts(file) : 0
  if (!repair) return {active, contacts, repaired: false}
  check(active >= 0, 'Unknown player model')
  check(ground.every(Number.isFinite) && ground.some(n => n !== 0) && Number.isFinite(angle),
    'Missing ground position')
  d.setUint8(pos(1, SV, 0xf8d002c2), 1)
  d.setInt32(pos(4, SV, 0x5acd5c38), 1)
  ground.forEach((v,i) => d.setFloat32(ped+4*i, v))
  d.setUint8(air, 0)
  const props = file.field(PED, 0xb74c2477)
  file.bytes.fill(0, props.at, props.at+props.size)
  for (let i = 0; i < 3; i++) {
    if (active !== i && !bad[i]) continue
    const xyzh = active === i ? [...ground, angle] : homes[i]
    for (let j = 0; j < 3; j++) d.setFloat32(coords[3*i+j], xyzh[j])
    d.setFloat32(heading[i], xyzh[3])
  }
  velocity.forEach(o => d.setFloat32(o, 0))
  d.setInt32(state(0xa67e710f), 1)
  d.setInt32(state(0x5888c408), 2)
  d.setInt32(state(0x961f1ebc), 1)
  for (const flag of [0x23badbe9, 0x6e8ca1bd]) d.setInt32(script(0x83b9ca30, flag), 0)
  house.forEach((o,i) => d.setFloat32(o, [...ground,angle][i]))
  const sentinel = script(0xbebe065d)
  if (d.getInt32(sentinel) === -1) d.setInt32(sentinel, 0)
  return {active, contacts, repaired: true}
}

export const isPSIN = bytes => String.fromCharCode(...bytes.subarray(0,4)) === 'PSIN'

function open(bytes, key, label) {
  check(bytes.length && bytes.length <= LIMIT && bytes.length % 16 === 0, label+' size')
  check(key?.length === 32, label+' key')
  const plain = decryptECB(bytes, key)
  check(isPSIN(plain), label+' key / PSIN')
  return plain
}

export function repair({xSave, xKey, fixGround = false}) {
  const raw = isPSIN(xSave) ? new Uint8Array(xSave) : open(xSave, xKey, 'Xbox 360')
  check(xKey?.length === 32, 'Xbox 360 key')
  let file = new Pso(raw)
  const padded = align(file.end + 20)
  const source = raw.length === padded ? raw : (() => { const b = new Uint8Array(padded); b.set(raw); return b })()
  if (source !== raw) file = new Pso(source)
  const fogLinear = tile(file.fog(), true)
  const contacts = cleanContacts(file)
  const emailsRemoved = sanitizeEmailInbox(file)
  const stats = {mode: 'repair', contacts, emailsRemoved}
  if (fixGround) {
    const ground = sanitize(file, {clean: false})
    stats.active = ground.active
    stats.repaired = ground.repaired
  }
  stats.hash = checksum(source, file.end, true)
  return {save: encryptECB(source, xKey), stats, fog: fogLinear}
}

export function convert({pcSave, template, pcKey, xKey, cleanup = true}) {
  check(xKey?.length === 32, 'Xbox 360 key')
  const data = isPSIN(pcSave) ? pcSave : open(pcSave.subarray(0x108), pcKey, 'PC')
  const tplData = isPSIN(template) ? template : open(template, xKey, 'Xbox 360')
  const pc = new Pso(data, true), xbox = new Pso(tplData)
  const pcRoot = pc.type(ROOT).fields
  for (const m of xbox.type(ROOT).fields.values()) {
    if (m.type !== 12 || m.sub !== 4) continue
    const target = xbox.pointer(xbox.root.at + m.offset)
    if (target && (target.hash === SV || target.hash === PED || target.hash === SCRIPT)) {
      check(pcRoot.has(m.hash) && pc.pointer(pc.root.at + pcRoot.get(m.hash).offset),
        'Missing required PC save section')
    }
  }
  check(pc.blocks.has(SV) && pc.blocks.has(PED) &&
    (pc.blocks.has(PC_SCRIPT) || pc.blocks.has(PC_ENHANCED_SCRIPT) || pc.blocks.has(SCRIPT)), 'Missing required PC save block')
  pc.fog()
  const {bytes, stats} = rebuild(pc, xbox)
  const output = new Pso(bytes)
  const fog = output.fog()
  const fogLinear = fog.slice()
  fog.set(tile(fog))
  stats.tiled = true
  if (cleanup) Object.assign(stats, sanitize(output))
  stats.emailsRemoved = sanitizeEmailInbox(output)
  stats.hash = checksum(bytes, output.end, true)
  return {save: encryptECB(bytes, xKey), stats, fog: fogLinear}
}
