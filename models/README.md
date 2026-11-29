# Hey NOVA wake-word model

NOVA does not include or rename a pretrained model. `models/hey_nova.onnx` must be a model trained for the phrase **“Hey NOVA”** and compatible with openWakeWord's ONNX inference API. Until that file is supplied, microphone mode stops with a clear setup message; `--demo` does not use the microphone.

The openWakeWord project documents a custom-model training workflow in its [README](https://github.com/dscripka/openWakeWord#training-new-models) and [example training configuration](https://github.com/dscripka/openWakeWord/blob/main/examples/custom_model.yml). Training requires audio/model-generation assets and is an optional, heavier step; it is not part of the Windows quick setup.

Check the license terms for the training code, generated voice samples, background audio, and resulting model. openWakeWord's source code is Apache-2.0, while models included with that project are separately licensed CC BY-NC-SA 4.0. NOVA does not download those models automatically.

