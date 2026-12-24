// AES on complete blocks only. State is column-major, like the serialized input.
const twice = x => (x << 1) ^ (x & 128 ? 0x11b : 0)
const sbox = new Uint8Array(256)
const inverse = new Uint8Array(256)

// Walk nonzero GF(256) elements and their reciprocals by multiplying by 3 and 1/3.
let p = 1, q = 1
sbox[0] = 0x63
do {
  p ^= twice(p)
  q ^= q << 1
  q ^= q << 2
  q ^= q << 4
  q = (q ^ (q & 128 ? 0x09 : 0)) & 255
  const t = q ^ (q << 1) ^ (q << 2) ^ (q << 3) ^ (q << 4)
  sbox[p] = t ^ (t >>> 8) ^ 0x63
  inverse[sbox[p]] = p
} while (p !== 1)

function expand(key) {
  const n = key.length
  if (!(key instanceof Uint8Array) || (n !== 16 && n !== 32)) throw Error('AES key size')
  const schedule = new Uint8Array(16 * (7 + n / 4))
  schedule.set(key)
  let rc = 1
  for (let i = n; i < schedule.length; i += 4) {
    const rotate = i % n === 0
    const substitute = rotate || (n === 32 && i % n === 16)
    for (let j = 0; j < 4; j++) {
      const x = schedule[i - 4 + ((j + Number(rotate)) % 4)]
      schedule[i + j] = schedule[i + j - n] ^ (substitute ? sbox[x] : x)
    }
    if (rotate) {
      schedule[i] ^= rc
      rc = twice(rc)
    }
  }
  return schedule
}

function mix(state, decrypt) {
  for (let i = 0; i < 16; i += 4) {
    let a = state[i], b = state[i+1], c = state[i+2], d = state[i+3]
    if (decrypt) {
      const u = twice(twice(a ^ c)), v = twice(twice(b ^ d))
      a ^= u
      c ^= u
      b ^= v
      d ^= v
    }
    const sum = a ^ b ^ c ^ d
    state[i]   = a ^ sum ^ twice(a ^ b)
    state[i+1] = b ^ sum ^ twice(b ^ c)
    state[i+2] = c ^ sum ^ twice(c ^ d)
    state[i+3] = d ^ sum ^ twice(d ^ a)
  }
}

function crypt(data, key, decrypt, iv) {
  if (!(data instanceof Uint8Array) || data.length % 16) throw Error('AES block size')
  if (iv !== null && (!(iv instanceof Uint8Array) || iv.length !== 16)) throw Error('AES IV size')
  const keys = expand(key)
  const out = new Uint8Array(data.length)
  const last = keys.length - 16
  const table = decrypt ? inverse : sbox
  const state = new Uint8Array(16), tmp = new Uint8Array(16)
  let prev = iv
  for (let at = 0; at < data.length; at += 16) {
    for (let i = 0; i < 16; i++) {
      state[i] = data[at+i] ^ keys[(decrypt ? last : 0) + i] ^ (!decrypt && prev ? prev[i] : 0)
    }
    for (let round = 16; round <= last; round += 16) {
      for (let i = 0; i < 16; i++) {
        const shift = (i & 3) * 4
        tmp[i] = table[state[(i + (decrypt ? -shift : shift)) & 15]]
      }
      if (!decrypt && round !== last) mix(tmp, false)
      const base = decrypt ? last - round : round
      for (let i = 0; i < 16; i++) state[i] = tmp[i] ^ keys[base+i]
      if (decrypt && round !== last) mix(state, true)
    }
    if (decrypt && prev) for (let i = 0; i < 16; i++) state[i] ^= prev[i]
    out.set(state, at)
    if (iv) prev = (decrypt ? data : out).subarray(at, at+16)
  }
  keys.fill(0)
  return out
}

export const encryptECB = (data, key) => crypt(data, key, false, null)
export const decryptECB = (data, key) => crypt(data, key, true, null)
export const encryptCBC = (data, key, iv) => crypt(data, key, false, iv)
export const decryptCBC = (data, key, iv) => crypt(data, key, true, iv)

export function parseKey(hex) {
  if (typeof hex !== 'string' || !/^[0-9a-f]{64}$/i.test(hex)) throw Error('Invalid AES-256 key')
  return Uint8Array.from(hex.match(/../g), pair => parseInt(pair, 16))
}
