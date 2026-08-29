Hazard: Revenge
=====================================

This package contains only the program. The game data is not included: copy these three
files from your original Hazard CD or installation into the folder with the program:

    hazard.pak
    visual.pak
    music.pak

Then start the program from that folder. It starts in fullscreen; add --windowed to play in a
window. Saved games and screenshots are written to the same folder.

Windows
    Double-click HazardRevenge.exe.

Linux
    In a terminal, in this folder:
        chmod +x HazardRevenge
        ./HazardRevenge

macOS (Apple Silicon)
    The program is not notarized, so macOS blocks it after download. In Terminal, in this folder:
        xattr -d com.apple.quarantine HazardRevenge
        ./HazardRevenge
