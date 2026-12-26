*Question for Grok*

So for the bottom line, proper use of bcq1 address types should provide quantum resistence by virtue of the public key not being available so long as the address is not recycled?

**Mostly yes — with important caveats.**

For standard **bc1q** addresses (native SegWit **P2WPKH**), proper use does give meaningful protection against a future quantum attack on secp256k1 **as long as the address has never been spent from**.

### Why this works
- A P2WPKH address encodes only a **hash** of the public key (`HASH160(pubkey)`).
- The full public key is revealed on-chain only when you spend from that address (it appears in the witness data so the network can verify the signature).
- Shor’s algorithm (the quantum threat to elliptic-curve cryptography) needs the public key. Without it, there is nothing practical for a quantum computer to attack.
- Hash functions themselves (SHA-256 + RIPEMD-160) are far more resistant; the best known quantum attack (Grover’s) gives only a quadratic speedup and is not considered a realistic break for these sizes.

So if you:
- Receive to a fresh bc1q address, and  
- Never spend from it (or move the coins to another fresh address before any quantum threat materializes),

then the public key stays hidden and those coins are effectively protected against a pure “break the ECC key” quantum attack.

### Important limitations
- **The protection ends the moment you spend.** Once the public key is published, it stays on the blockchain forever. Any remaining balance at that address (or later deposits to it) becomes exposed.
- **Address reuse after spending** completely defeats the benefit for those coins.
- This is **not** true post-quantum cryptography. It is a form of “hash-then-reveal” defense-in-depth. Bitcoin’s signatures are still based on secp256k1. A sufficiently powerful quantum computer that appears while a transaction is sitting in the mempool could theoretically race to steal funds during that short window, but that requires a much faster machine than a long-exposure attack on already-revealed keys.
- **bc1p (Taproot)** is different: it puts a public key on-chain from the start, so it does **not** get this hiding benefit.
- Very long bc1q addresses can be P2WSH (script hashes); exposure then depends on what the script contains when spent.

### Practical bottom line
Yes — using modern HD wallets that automatically give you a fresh **bc1q** address for every receive, and avoiding reuse, is currently one of the strongest practical ways to keep Bitcoin funds protected against the known quantum threat to secp256k1. The coins stay behind a hash until you choose to move them. Many people treat this as good enough for the foreseeable future, while the community works on actual post-quantum signature schemes.

It is still wise to stay aware of developments: once quantum computers capable of breaking secp256k1 become realistic, the ecosystem will need (and is already discussing) upgrades that replace the signature scheme itself.
