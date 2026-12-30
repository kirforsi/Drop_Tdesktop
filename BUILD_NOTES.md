# DropGram build notes (not verified by a build run)

1. Server: SERVER_IPV4 = 177.3.208.223 (set in .github/workflows/build.yml).
2. DC 2 only: the patcher still writes the same server to DCs 1-5 and the test tables.
   Open question: keep Telegram defaults for DCs 1, 3, 4, 5, or send them to the server too.
   Not changed yet.
3. serde pin: FIXED by patch. wallet-engine at e59e0d89d7ee90c388bf36e3334c5b276f396697
   pins serde 1.0.229, which is yanked on crates.io. Patch file:
     Telegram/ThirdParty/patches/wallet-engine.patch
   It moves serde, serde_core and serde_derive to 1.0.228 (crates.io checksums checked),
   sets serde_derive to syn 2.0.119, and changes the root Cargo.toml and crates/* pins.
   It applies cleanly to the pinned commit (git apply --check). Cargo.lock was edited by hand,
   not regenerated, so cargo has not verified it. If the build reports a lock mismatch, run
   `cargo update -p serde --precise 1.0.228` in the wallet-engine checkout and replace the patch.
   prepare.py reads depends:patches/wallet-engine.patch, so the file must be in the directory
   that holds the other patches (desktop-app/patches, the Telegram/ThirdParty/patches submodule).
   Commit it there, or the stage will fail on the missing dependency.
4. Not built: the build needs Windows, MSVC and hours of compile time.
