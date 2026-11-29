# Third-party notices

NOVA's source files in this repository were written for this project. The following packages are optional runtime dependencies and are installed by `setup-voice.ps1`; their source is not copied into this repository.

| Package | Purpose | License/source |
| --- | --- | --- |
| [openWakeWord](https://github.com/dscripka/openWakeWord) | Wake-word inference | Apache-2.0 for project code. The upstream repository's bundled pretrained models are separately licensed CC BY-NC-SA 4.0; NOVA does not bundle or auto-download them. |
| [faster-whisper](https://github.com/SYSTRAN/faster-whisper) | CPU INT8 multilingual speech recognition | MIT |
| [python-sounddevice](https://github.com/spatialaudio/python-sounddevice) | Microphone access through PortAudio | MIT |
| [NumPy](https://github.com/numpy/numpy) | PCM conversion for model adapters | BSD-3-Clause |

Model weights, including Whisper weights and any user-supplied Hey NOVA wake-word model, have separate terms from the Python packages. Review their model-card and dataset licenses before redistributing them. Transitive package dependencies are installed by pip and retain their own licenses.

## JARVIS architecture reference

The design was informed by [Sharmakunal7777/Jarvis](https://github.com/Sharmakunal7777/Jarvis). The current default-branch root contents and `LICENSE` path were checked on 2026-11-29; the repository has no root `LICENSE` file (the `LICENSE` lookup returns 404). No JARVIS source code has been copied into NOVA. This reference is for high-level architecture only.

