"""Log real packaged components and profile references; isolated profile only."""
import subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1]
cmd=[str(root/'Build/Mac-Walkthrough/HumanFishing.app/Contents/MacOS/HumanFishing'),'/Game/HumanFishing/Maps/L_ShorePrototype','-NullRHI','-unattended','-nosound','-UserDir=/private/tmp/hf-oracle-component-profile','-abslog=/private/tmp/hf-oracle-components.log','-ExecCmds=hf.dev on,hf.dev spawn TideOracle,getall StaticMeshComponent StaticMesh,getall HumanFishingCatalog Types,quit']
raise SystemExit(subprocess.run(cmd,stdout=subprocess.DEVNULL,stderr=subprocess.STDOUT,timeout=60).returncode)
