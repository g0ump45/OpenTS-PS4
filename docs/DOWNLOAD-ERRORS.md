# Download error explanations — next update

Implemented in source after 0.5.2. Existing 0.5.2 PKGs are preserved and do not contain this change yet.

Download failures show the operation, original hexadecimal code, a plain-language explanation and a suggested next step. The same message is written to the USB log. Native service failures also log the PS4's UTC clock as `PS4_SETUP_CLOCK`, so clock problems can be diagnosed without guessing. Certificate verification remains enabled.

For example, `0x8095F00E` explains that the certificate is not valid yet and the PS4 clock may be behind, with directions to Settings > Date and Time. `0x8095F00D` explains certificate expiration or a clock that is ahead. Other messages cover certificate name/issuer problems, TLS rejection, network failures, timeouts, DNS lookup and download-service memory exhaustion. Unknown codes explicitly say the cause is unrecognized and ask for the USB log.

HTTP responses retain their numeric status and explain access refusal (403), missing/removed files (404/410), rate limiting (429), and temporary server failures (5xx). Other responses use a cautious fallback. Read failures, status-query failures and header-query failures now retain their native code too; partial download files are kept for retry.

The existing setup screen holds the error until the user acts. Regression checks reproduce its three-line word wrapping to ensure the tested native-code explanations fit. These messages are currently English, matching the setup UI.

Error-code references: [PS4 SSL codes](https://www.psdevwiki.com/ps4/Template%3ACE), [PS4 network/HTTP codes](https://www.psdevwiki.com/ps4/Template%3ANW). Neither a clock error nor an unknown download failure instructs the user to update console firmware or disable certificate checks.

Validation: `evidence/download-error-explanations-tests.txt`. Production downloader tested against the API-contract fixture for full/resumed downloads, ignored Range restart, safe redirects, known and unknown errors, readable messages and preservation of partial files. The changed source also compiles for OpenOrbis x86-64. This is not physical-console testing and does not emulate actual TLS handshakes.

To run the focused host checks on Linux/WSL from the repository root:

```sh
g++ -std=c++20 -DOPENTS_PS4_HOST_TEST -DOPENTS_PS4_HTTP_TEST \
  platform/setup/download.cpp tests/setup_native_stubs.cpp tests/setup_download_test.cpp \
  -o /tmp/opents-download-test
python3 scripts/test-setup-native-http.py /tmp/opents-download-test
```
