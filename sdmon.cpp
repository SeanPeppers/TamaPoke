#include "sdmon.h"
#include "pin_config.h"
#include <FS.h>
#include <LittleFS.h>
static fs::FS &SpriteFS = LittleFS;

bool sdReady = false;
bool sdDirty = false;
SdThumbs thumbs;

#include <miniz.h>  // inflate from the chip's ROM: adds no code to the app

// Reads a whole sprite file into PSRAM. A "TPKZ" file (tools/compress_sprites.py) is
// "TPKZ", u32 unpacked size, zlib stream; anything else is returned as it is.
static uint8_t *readBlob(File &f, uint32_t maxSize, uint32_t &size) {
  size = f.size();
  if (size < 10 || size > maxSize) return nullptr;
  uint8_t *raw = (uint8_t *)ps_malloc(size);
  if (!raw || f.read(raw, size) != size) {
    free(raw);
    return nullptr;
  }
  if (memcmp(raw, "TPKZ", 4) == 0) {
    uint32_t unpacked;
    memcpy(&unpacked, raw + 4, 4);
    uint8_t *out = nullptr;
    // ~11 KB: too big for the loop task's stack
    tinfl_decompressor *inflator = (tinfl_decompressor *)ps_malloc(sizeof(tinfl_decompressor));
    if (inflator && unpacked >= 10 && unpacked <= maxSize) out = (uint8_t *)ps_malloc(unpacked);
    bool ok = false;
    if (out) {
      tinfl_init(inflator);
      size_t inLen = size - 8, outLen = unpacked;
      tinfl_status st =
          tinfl_decompress(inflator, raw + 8, &inLen, out, out, &outLen,
                           TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF |
                               TINFL_FLAG_COMPUTE_ADLER32);
      ok = st == TINFL_STATUS_DONE && outLen == unpacked;
    }
    free(inflator);
    free(raw);
    if (!ok) {
      free(out);
      return nullptr;
    }
    size = unpacked;
    return out;
  }
  return raw;
}

bool PmdMon::load(uint16_t dexNum, bool shiny) {
  unload();
  if (!sdReady) return false;

  char path[28];
  snprintf(path, sizeof(path), "/mons/p%s%03u.bin", shiny ? "s" : "", dexNum);
  File f = SpriteFS.open(path, FILE_READ);
  if (!f && shiny) {  // no PMD shiny: uses the normal one
    snprintf(path, sizeof(path), "/mons/p%03u.bin", dexNum);
    f = SpriteFS.open(path, FILE_READ);
  }
  if (!f) return false;

  uint32_t size;
  blob = readBlob(f, 3UL * 1024 * 1024, size);
  f.close();
  if (!blob || memcmp(blob, "TPK2", 4) != 0) {
    free(blob);
    blob = nullptr;
    return false;
  }

  uint8_t nActs = blob[4];
  memcpy(&palCount, blob + 5, 2);
  if (palCount > 256 || (uint32_t)7 + palCount * 2 > size) {
    unload();
    return false;
  }
  memcpy(pal, blob + 7, palCount * 2);

  const uint8_t *p = blob + 7 + palCount * 2;
  const uint8_t *end = blob + size;
  for (uint8_t i = 0; i < nActs && p + 4 <= end; i++) {
    uint8_t id = p[0], w = p[1], h = p[2], nf = p[3];
    p += 4;
    if (id >= PMD_NACTS || nf > 24) {
      unload();
      return false;
    }
    // checks that ms[] and the frame data fit in the blob (truncated file)
    uint32_t bytes = (uint32_t)nf * 2 + (uint32_t)w * h * nf;
    if (w == 0 || h == 0 || nf == 0 || p + bytes > end) {
      unload();
      return false;
    }
    PmdAct &a = acts[id];
    a.w = w;
    a.h = h;
    a.frames = nf;
    for (uint8_t k = 0; k < nf; k++) {
      a.ms[k] = p[0] | (p[1] << 8);
      if (a.ms[k] == 0) a.ms[k] = 100;  // never 0: pmdFrameAt() would loop without advancing
      p += 2;
    }
    a.data = p;
    p += (uint32_t)w * h * nf;
    // lowest row with content in any frame: anchor by the feet
    uint8_t base = 1;
    for (uint8_t f = 0; f < nf; f++) {
      const uint8_t *fr = a.data + (uint32_t)f * w * h;
      for (int r = h - 1; r >= 0; r--) {
        bool any = false;
        for (int c = 0; c < w && !any; c++)
          if (fr[r * w + c] != 0xFF) any = true;
        if (any) {
          if (r + 1 > base) base = r + 1;
          break;
        }
      }
    }
    a.base = base;
  }
  loaded = true;
  Serial.printf("loaded %s (%lu KB)\n", path, (unsigned long)(size / 1024));
  return true;
}

void PmdMon::unload() {
  if (blob) {
    free(blob);
    blob = nullptr;
  }
  for (auto &a : acts) {
    a.w = a.h = a.frames = a.base = 0;
    a.data = nullptr;
  }
  loaded = false;
}

bool SceneArt::load(uint8_t b) {
  if (b == biome) return blob != nullptr;
  free(blob);
  blob = nullptr;
  biome = b;
  if (!sdReady) return false;
  char path[20];
  snprintf(path, sizeof(path), "/mons/bg%u.bin", b);
  File f = SpriteFS.open(path, FILE_READ);
  if (!f) return false;
  uint32_t size = 0;
  blob = readBlob(f, 128UL * 1024, size);
  f.close();
  bool ok = blob && size > 7 && memcmp(blob, "TPBG", 4) == 0;
  if (ok) {
    w = blob[4];
    h = blob[5];
    colours = blob[6];
    ok = w && h && size == 7 + colours * 3 + (uint32_t)w * h;
  }
  if (!ok) {
    free(blob);
    blob = nullptr;
  }
  return ok;
}

void SdThumbs::unload() {
  if (data) {
    free(data);
    data = nullptr;
  }
  loaded = false;
  count = 0;
  size = 0;
}

bool SdThumbs::load() {
  unload();  // reload without leaking the previous blob
  if (!sdReady) return false;
  File f = SpriteFS.open("/mons/thumbs.bin", FILE_READ);
  if (!f) {
    Serial.println("no thumbs.bin (gallery without thumbnails)");
    return false;
  }
  uint32_t sz;
  data = readBlob(f, 2UL * 1024 * 1024, sz);
  f.close();
  if (!data || memcmp(data, "TPTH", 4) != 0) {
    Serial.println("thumbs.bin invalido");
    free(data);
    data = nullptr;
    return false;
  }
  memcpy(&count, data + 4, 2);
  // the offset table (one per species) must fit entirely in what was read
  if ((uint32_t)6 + 4UL * count > sz) {
    Serial.println("thumbs.bin invalido (tabla de offsets)");
    unload();
    return false;
  }
  size = sz;
  loaded = true;
  Serial.printf("thumbnails loaded: %u (%lu KB)\n", count, (unsigned long)(sz / 1024));
  return true;
}

const uint8_t *SdThumbs::get(int16_t dex) const {
  if (!loaded || dex < 1 || dex > count) return nullptr;
  uint32_t off;
  memcpy(&off, data + 6 + 4 * (dex - 1), 4);
  // the offset comes from the file unchecked: without this, a truncated
  // or corrupt thumbs.bin made reads go outside the PSRAM allocation
  if (off > size - 3) return nullptr;  // the w,h,palCount header must fit (size >= 10 always)
  uint32_t need = 3 + (uint32_t)data[off + 2] * 2 + (uint32_t)data[off] * data[off + 1];
  if (need > size || off > size - need) return nullptr;  // and the whole blob too
  return data + off;
}

// only boards with SDMMC (original 1.75 and 1.28 ball) can format; on the others SDFORMAT gives ERR

bool sdBegin() {
  // Do not auto-format: a failed mount almost always means the LittleFS image
  // has not been flashed yet, and formatting would wipe a later write.
  // Partition label "storage" matches partitions.csv. Mount at "/littlefs"
  // (ESP-IDF VFS rejects "/") ; fs::FS paths like /mons/... are relative to
  // that mount point, so SpriteFS.open() does not need a prefix.
  sdReady = LittleFS.begin(false, "/littlefs", 10, "storage");
  if (sdReady) {
    Serial.printf("LittleFS mounted: %llu KB used of %llu KB\n", LittleFS.usedBytes() / 1024ULL,
                  LittleFS.totalBytes() / 1024ULL);
    LittleFS.mkdir("/mons");
  } else {
    Serial.println("LittleFS not mounted (run tools/flash.sh)");
  }
  return sdReady;
}

bool SdMon::load(uint16_t dexNum, bool shiny) {
  unload();
  if (!sdReady) return false;

  char path[24];
  snprintf(path, sizeof(path), "/mons/%s%03u.bin", shiny ? "s" : "", dexNum);
  File f = SpriteFS.open(path, FILE_READ);
  if (!f && shiny) {  // no shiny variant: uses the normal one
    snprintf(path, sizeof(path), "/mons/%03u.bin", dexNum);
    f = SpriteFS.open(path, FILE_READ);
  }
  if (!f) {
    Serial.printf("no existe %s\n", path);
    return false;
  }

  char magic[4];
  uint16_t header[4];
  if (f.read(reinterpret_cast<uint8_t *>(magic), 4) != 4 || memcmp(magic, "TPK1", 4) != 0 ||
      f.read(reinterpret_cast<uint8_t *>(header), 8) != 8) {
    f.close();
    return false;
  }
  w = header[0];
  h = header[1];
  frames = header[2];
  frameMs = header[3];
  // bounds the dimensions: avoids an overflowed or absurd size with a corrupt file
  if (f.read(reinterpret_cast<uint8_t *>(&palCount), 2) != 2 || palCount > 256 || w == 0 || w > 256 ||
      h == 0 || h > 256 || frames == 0 || frames > 64) {
    f.close();
    return false;
  }
  if (f.read(reinterpret_cast<uint8_t *>(pal), palCount * 2) != palCount * 2) {
    f.close();
    return false;
  }

  uint32_t size = (uint32_t)w * h * frames;
  data = (uint8_t *)ps_malloc(size);
  if (!data) {
    Serial.println("sin PSRAM para el sprite");
    f.close();
    return false;
  }
  uint32_t got = f.read(data, size);
  f.close();
  if (got != size) {
    Serial.printf("%s cut short (%lu of %lu)\n", path, (unsigned long)got, (unsigned long)size);
    unload();
    return false;
  }

  // integer zoom so the pet is ~200 px tall on screen
  scale = 200 / h;
  if (scale < 2) scale = 2;
  if (scale > 5) scale = 5;

  Serial.printf("loaded %s: %ux%u x%u frames @%ums, scale %u\n", path, w, h, frames, frameMs, scale);
  loaded = true;
  return true;
}

void SdMon::unload() {
  if (data) {
    free(data);
    data = nullptr;
  }
  loaded = false;
}

// ---------------------------------------------------------------------------
// USB upload protocol (to fill sprite storage (SD or LittleFS) over USB):
// PUT <path> <bytes>\n  + raw data   -> "OK" ... "DONE"
// LS\n                                   -> listing of /mons
// SDINFO\n                               -> space, and whether the card reads or can be formatted
// SDFORMAT\n                             -> formats a card that does not mount; if it already reads, ERR
// Use with tools/send_sd.py
// ---------------------------------------------------------------------------

bool sdSerialCommand(const String &line) {
  if (line.startsWith("PUT ")) {
    int sp = line.lastIndexOf(' ');
    String path = line.substring(4, sp);
    uint32_t size = line.substring(sp + 1).toInt();
    if (!sdReady || size == 0 || size > 4 * 1024 * 1024) {
      Serial.println("ERR");
      return true;
    }
    if (!path.startsWith("/")) path = "/" + path;
    // restricts writes to /mons/: the path arrives as-is from the serial line,
    // unsanitized, so a crafted PUT could write anywhere on the card. The two real
    // clients (tools/send_sd.py and web/index.html) already send names with the
    // mons/ prefix.
    if (!path.startsWith("/mons/") || path.indexOf("..") >= 0) {
      Serial.println("ERR");
      return true;
    }
    // FILE_WRITE APPENDS if the file already exists, so retrying a half-written
    // one made it longer instead of replacing it: the sprite ended up corrupt and
    // larger than the original. It matters more now that the installer resumes
    // interrupted transfers, because it retries exactly the ones that failed.
    if (SpriteFS.exists(path)) SpriteFS.remove(path);
    File f = SpriteFS.open(path, FILE_WRITE);
    if (!f) {
      Serial.println("ERR");
      return true;
    }
    Serial.println("OK");
    static uint8_t buf[2048];
    uint32_t remaining = size;
    Serial.setTimeout(5000);
    while (remaining > 0) {
      size_t want = remaining > sizeof(buf) ? sizeof(buf) : remaining;
      size_t n = Serial.readBytes(buf, want);
      if (n == 0) break;  // timeout
      // without checking the return value, a full card or a write failure still gave
      // DONE and left a truncated file on the SD: exactly the corrupt entry we must
      // guard against later when loading the sprite
      if (f.write(buf, n) != n) break;
      remaining -= n;
      Serial.println("#");  // ack: ready for the next block
    }
    f.close();
    Serial.setTimeout(1000);
    // a partial file is useless: the cut-off sprite stayed on the card until retried
    if (remaining != 0) SpriteFS.remove(path);
    sdDirty = (remaining == 0);
    Serial.println(remaining == 0 ? "DONE" : "ERR");
    return true;
  } else if (line == "SDINFO") {  // remote diagnosis of "it does not recognize my SD"
    Serial.printf("total=%llu used=%llu\n", (unsigned long long)LittleFS.totalBytes(),
                  (unsigned long long)LittleFS.usedBytes());
    // the web installer only offers formatting if it sees canformat=1
    Serial.printf("ready=%d canformat=%d\n", sdReady ? 1 : 0, 0);
    Serial.println("DONE");
    return true;
  } else if (line == "SDFORMAT") {  // formats a card that does not mount to FAT32 (erases it entirely)
    Serial.println("ERR");
    return true;
  } else if (line == "LS") {
    File dir = SpriteFS.open("/mons");
    if (dir) {
      File e;
      while ((e = dir.openNextFile())) {
        Serial.printf("%s %lu\n", e.name(), (unsigned long)e.size());
        e.close();
      }
      dir.close();
    }
    Serial.println("DONE");
    return true;
  }
  return false;
}
