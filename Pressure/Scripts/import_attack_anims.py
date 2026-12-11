"""
Imports the punch chain and A_YoyoThrow (ArtSource/Animations/build_attack_anims.py) and checks them the same
way as the inspect clips (head/spine on the first and last frames match MM_Idle).

  UnrealEditor-Cmd.exe Pressure.uproject -run=pythonscript -script=<this file> -unattended -nullrhi
"""
import os

import unreal

HERE = os.path.join(unreal.Paths.project_dir(), "Scripts", "import_inspect_anims.py")
code = open(HERE, encoding="utf-8").read().replace(
    'CLIPS = ("A_Inspect_LeftHand", "A_Inspect_RightHand")', 'CLIPS = ("A_Punch", "A_PunchLeft", "A_PunchOverhead", "A_YoyoThrow")')
exec(compile(code, HERE, "exec"))
