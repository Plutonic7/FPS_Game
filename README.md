# **PRESSURE**
*A fast-paced, competitive 3v3 hero shooter built around movement mastery, combo-based combat, weapon customization, and strategic team progression*

The full game design is in [`Plan.md`](Plan.md). The Unreal project is in [`Pressure/`](Pressure).

## Testing the current build

### You need
- **Unreal Engine 5.8** (from the Epic Games Launcher)
- **Visual Studio 2026** with the *Game development with C++* workload. UE 5.8 does not support VS 2022. Opening `Pressure/.vsconfig` in the Visual Studio Installer selects the right components for you.
- **Git LFS**. Maps and assets are stored with it, and a clone without it gives you broken placeholder files.

### Get it running
```
git lfs install
git clone https://github.com/Plutonic7/FPS_Game.git
```
Then open `Pressure/Pressure.uproject`. When it asks to rebuild the missing `Pressure` module, click **Yes**. The first compile takes a few minutes.

### Controls (movement milestone 1)
| Input | Action |
|---|---|
| WASD / mouse | Move / look |
| Space | Jump. Press again in the air to double jump. |
| **Hold Space** | Bunny hop: you jump again the instant you land, keeping all your speed |
| Strafe + turn in the air | Air strafe: hold A (or D) and turn the mouse the same way to gain speed (caps at 1800) |

Type `pressure.MovementDebug 1` in the console (`~`) to show speed, movement mode and jump count on screen.

### Test in multiplayer
In the editor, open the **Play** dropdown and set **Number of Players: 2** and **Net Mode: Play As Listen Server**. For realistic lag, go to *Editor Preferences → Level Editor → Play → Network Emulation* and set about 100 ms. Test on the **client** window: if you snap backward (rubber-band), please open an issue saying what you were doing.
