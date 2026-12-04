"""Import the final teaching loops, then audit their packaged dependency roots."""
import runpy
from pathlib import Path
import unreal

project=Path(unreal.Paths.project_dir()).resolve()
for task in ['import_tutorial_media.py','audit_assets.py']:
    runpy.run_path(str(project/'Scripts'/task))
unreal.log('HF_ONBOARDING_ASSETS_READY')
