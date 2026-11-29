# NOVA

NOVA is a modular Windows voice-assistant foundation for a CPU-only laptop. The first milestone separates a C++ agent core from a Python voice service and keeps their IPC connection on `127.0.0.1`.

## Current milestone

- A C++17 core with a loopback-only newline-delimited JSON server.
- A Python voice service with bounded microphone buffering, openWakeWord adapter, energy VAD and silence endpointing, CPU INT8 faster-whisper adapter, and a configurable TTS interface.
- Interfaces for local/cloud LLM providers, memory storage, and a strict tool registry.
- `--demo` exercises the Python-to-C++ IPC protocol without a microphone, model downloads, or secrets.
- The default tool allowlist is empty. The core has only a harmless `system.time` example; tools are denied unless their exact names are allowlisted. Confirmation-requiring tools stay blocked unless a trusted UI explicitly confirms them. The voice service cannot claim confirmation.
- Transcript contents are not logged or persisted. The current memory implementation is in-memory only.

The demo is a protocol milestone. It does not provide an LLM answer, and it does not prove that microphone capture, wake-word accuracy, Tamil recognition quality, or TTS works on a particular laptop. No audio models are loaded in demo mode.

## JARVIS reference and source reuse

NOVA itself has no project license selected yet, so no license file is included. Keep this repository private unless and until you choose its sharing terms.

The requested reference is [Sharmakunal7777/Jarvis](https://github.com/Sharmakunal7777/Jarvis). Its current default-branch root has no `LICENSE` file, and GitHub's `LICENSE` lookup returns 404. NOVA therefore does **not** copy JARVIS source files. The repository informed only high-level component choices. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Windows setup

Use Python 3.11 and install CMake plus a C++17 compiler such as Visual Studio Build Tools with the Desktop development with C++ workload.

```powershell
.\scripts\setup.ps1
.\scripts\build-core.ps1
.\scripts\build-core.ps1 -RunTests
.\scripts\run-demo.ps1
```

`setup.ps1` installs the lightweight Python package and copies a local config example. It does not install audio/model packages or download weights. `run-demo.ps1` starts the core on loopback, runs the IPC check, then stops the core.

To install optional microphone and speech dependencies:

```powershell
.\scripts\setup.ps1 -WithVoicePackages
```

To run microphone mode, first build and start `build\Release\nova-core.exe` in one terminal, then run this in another:

```powershell
.\.venv\Scripts\Activate.ps1
nova-voice
```

The first microphone-mode use may download the Whisper `base` model from its upstream model host. This is separate from package installation. For slower CPU or limited disk space, try a smaller supported Whisper model such as `tiny`; larger models use more memory and storage. No CUDA is required or assumed.

## Hey NOVA wake word

There is no pretrained openWakeWord model for **“Hey NOVA”** in this repository. The adapter loads only `models/hey_nova.onnx`; it will not silently substitute a differently trained “Hey Jarvis” model. Train and validate a custom model using the openWakeWord documentation, review all training-data and model licenses, and place the resulting ONNX file at that path. See [models/README.md](models/README.md).

The openWakeWord library code is Apache-2.0, but the upstream bundled pretrained models use CC BY-NC-SA 4.0. NOVA does not bundle or auto-download those model files.

## Architecture

```text
Microphone (16 kHz mono, 20 ms frames)
  -> openWakeWord adapter (custom Hey NOVA ONNX model)
  -> energy VAD + silence endpointing
  -> faster-whisper (CPU INT8, multilingual auto-detection)
  -> loopback JSONL IPC
  -> C++ Agent Core
       -> ILlmProvider (local/cloud adapters implement the same interface)
       -> IMemoryStore (in-memory default)
       -> ToolRegistry (exact allowlist + confirmation gate)
  -> TTSBackend (silent or console now; add a platform voice adapter later)
```

Python uses 20 ms frames. The wake-word adapter joins four frames into the 80 ms blocks expected by openWakeWord. Endpointing uses a small RMS gate to keep the base install light; the VAD interface can be replaced with a neural model later.

## Resource profile

Multilingual recognition uses Whisper's language detection by default. Set the local configuration's stt.language field to ta or en to force Tamil or English.

The code is CPU-first and does not require a GPU. Microphone and wake-word inference use small streaming blocks. Whisper is lazy-loaded only after wake detection, with `base`, CPU, and INT8 as defaults. The first model download and actual performance have not been measured on the target i3 / 8 GB machine. Larger Whisper models, local LLMs, neural VAD, and custom wake-word training are optional and can be too heavy for 8 GB RAM or a 256 GB SSD.

## Configuration and safety

Copy `config/nova.example.json` to `config/nova.json` if you want local changes; the setup script does this. The local service refuses to bind to any host other than `127.0.0.1`. API keys do not belong in config or source; future providers should read credentials from environment variables named by the config. No provider or key is active by default.

The current voice path accepts transcripts but returns a message that no provider is configured. No shell, file-write, browser, desktop-control, purchase, or messaging tools are registered. Add tools narrowly, keep an exact allowlist, and route confirmation through a trusted user-facing prompt rather than model-generated content.
To allow the harmless time example for direct IPC clients, set the `NOVA_ALLOWED_TOOLS` environment variable to the exact value `system.time` before starting the core. The Python voice service does not request tools.

## Checks

Python unit checks use only the standard library and run with:

```powershell
python -m unittest discover -s tests -v
```

C++ checks are added to CTest and can be run with `.\scripts\build-core.ps1 -RunTests` on a machine with CMake and a C++17 compiler. Do not treat a passing demo or unit suite as proof of microphone/model quality.


