// Use the same decoder, input length and output margin as DecompressNoAlloc.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <pgmspace.h>
#include "unishox.h"
#include "styles.inc"

template <size_t N, size_t M>
bool check(const char *name, const char (&plain)[N], const char (&packed)[M], size_t size) {
  if (size != N - 1 || strlen(plain) != size || strlen(packed) != M - 1) {
    fprintf(stderr, "%s: invalid size or embedded NUL\n", name);
    return false;
  }
  char decoded[N + 2] = {};
  Unishox codec;
  int32_t len = codec.unishox_decompress(packed, strlen(packed), decoded, size);
  size_t pos = 0;
  while (pos < size && decoded[pos] == plain[pos]) {
    ++pos;
  }
  if (len != static_cast<int32_t>(size) || pos != size) {
    fprintf(stderr, "%s: first difference at byte %zu, decoded %d, expected %zu\n",
            name, pos, static_cast<int>(len), size);
    return false;
  }
  printf("%s: %zu source bytes, %zu compressed, identical after C++ decoding\n",
         name, size, M - 1);
  return true;
}

int main() {
  bool ok = true;
#include "checks.inc"
  return ok ? 0 : 1;
}
