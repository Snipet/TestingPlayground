### FunkGui 0.29.0 under the editor

**Changed**
- The editor is drawn by FunkGui 0.29.0 (was 0.27.0). Nothing it draws changes. Your host now sees F1 to F12 and
  Insert go by the editor first; the editor never uses them and hands them back, so they do what your host does with
  them, as before.
- Settings, About names two more licences, stb's and nanosvg's (code FunkGui now compiles in); each plug-in bundle
  and the Claude Desktop extension carry their licence files. In a build without the GPU layer (Windows and Linux with
  `FP_WITH_GPU` off) the font's licence is now where every other build has it, the VST3's `Contents/Resources`.
