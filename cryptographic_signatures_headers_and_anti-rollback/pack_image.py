#!/usr/bin/env python3
"""keygen | pubkey | pack app.bin out.bin sec_cnt   (needs: cryptography)"""
import hashlib, os, struct, sys
from cryptography.hazmat.primitives import serialization as ser
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey

IMG_MAGIC, IMG_HDR_SIZE, KEY = 0x96F3B83D, 0x400, "key.pem"

def load():
    with open(KEY, "rb") as f:
        return ser.load_pem_private_key(f.read(), password=None)

cmd = sys.argv[1]
if cmd == "keygen":
    pem = Ed25519PrivateKey.generate().private_bytes(
        ser.Encoding.PEM, ser.PrivateFormat.PKCS8, ser.NoEncryption())
    fd = os.open(KEY, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    os.write(fd, pem)
    os.close(fd)
elif cmd == "pubkey":
    pub = load().public_key().public_bytes(ser.Encoding.Raw, ser.PublicFormat.Raw)
    body = ", ".join(f"0x{b:02x}" for b in pub)
    with open("pubkey.h", "w") as f:
        f.write("#pragma once\n#include <stdint.h>\n"
                f"static const uint8_t ed25519_pubkey[32] = {{ {body} }};\n")
elif cmd == "pack":
    src, out, cnt = sys.argv[2], sys.argv[3], int(sys.argv[4])
    with open(src, "rb") as f:
        payload = f.read()
    reset = struct.unpack_from("<I", payload, 4)[0]
    if not 0x08008400 <= reset < 0x08008400 + len(payload):
        sys.exit(f"reset vector 0x{reset:08x}: app not linked at 0x08008400")
    prefix = struct.pack("<IIII", IMG_MAGIC, IMG_HDR_SIZE, len(payload), cnt)
    digest = hashlib.sha256(prefix + payload).digest()
    sig = load().sign(prefix + digest)
    with open(out, "wb") as f:
        f.write((prefix + digest + sig).ljust(IMG_HDR_SIZE, b"\x00") + payload)
    print(f"{out}: size={len(payload)} sec_cnt={cnt} sha256={digest.hex()}")
else:
    sys.exit(__doc__)
