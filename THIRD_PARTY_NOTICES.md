# Third-party source and licenses

The multi-party coordinator and experiment harness are new. Native primitive
wrappers, the extended OKVS encoder, dependency adaptations and build context
are derived from the user-provided mpc-anon/three-party-sample-alignment
reference at 5ccb2ea. PUPSI code is not included; its organization was inspected.

- `vendor/volepsi.tar`: Visa-Research/volepsi at the commit in manifest.json;
  MIT license and upstream file notices are retained inside the archive.
- `vendor/sparsehash.tar`: sparsehash/sparsehash-c11 at the pinned commit;
  its copyright and license files remain in the archive.
- The pinned public base image supplies libOTe, cryptoTools, coproto, macoro,
  Boost, libsodium and libdivide. Their original licenses apply. The build
  compiles against those libraries; no license is assigned to them by this
  project. Consult the corresponding upstream repositories and image sources.

The adaptation script is part of the reproducible build and changes are
explicitly documented. No mock crypto, fixed cryptographic seeds, plaintext
membership replacement or fabricated performance series is used in native
measurements. Newly written project code currently has no selected open-source
license; the authors retain the choice of licensing it later.
