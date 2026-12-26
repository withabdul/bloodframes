# Vendored sources

- QuickJS-ng v0.19.0, `quickjs-amalgam.zip` from the official GitHub release, sha256 `755a7a2f1c432402e31d7b7e903be09ce30d73a3be6ed4c9f219e1c0621946c7`. MIT, see `quickjs/LICENSE`.

GSAP 3.15.1 is used only by the tests. Its license does not allow a copy in this repository, so `sh setup-tests.sh` downloads it and checks the hashes. The hashes match the files in the npm tarball with integrity `sha512-63yjWRFWj3QRP1UOuD8kcidCcy3nxb1mMRpwHr/xJRvPfm9GtWOXFAYUiL0ro1fgPq2nY53LR+98pAgy9BumBg==`.

anime.js 4.0.2 and 3.2.2 (MIT) and lottie-web 5.12.2 (MIT) are used only by the tests. `sh setup-tests.sh` downloads them and checks the hashes.
