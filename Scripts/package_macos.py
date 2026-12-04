#!/usr/bin/env python3
"""Build/cook/archive the current UE 5.2 Mac game with a scoped Xcode shim."""
import os
from pathlib import Path
import subprocess
import shutil
import signal
import time

project = Path(__file__).resolve().parents[1]
engine = Path(os.environ.get('UE_ROOT', '/Users/Shared/Epic Games/UE_5.2')) / 'Engine'
work = Path('/private/tmp/humanfishing-package-ue52')
work.mkdir(parents=True, exist_ok=True)
env = os.environ.copy()
major = int(subprocess.check_output(['xcodebuild', '-version'], text=True).split()[1].split('.')[0])
ubt = '-architecture=arm64'
if major > 15:
    shim = work / 'tools'
    shim.mkdir(exist_ok=True)
    launcher = shim / 'xcodebuild'
    launcher.write_text('#!/bin/sh\nif [ "$#" -eq 1 ] && [ "$1" = "-version" ]; then\n'
                        "printf 'Xcode 15.4\\nBuild version 15F31d\\n'\nexit 0\nfi\n"
                        'exec /usr/bin/xcodebuild "$@"\n')
    launcher.chmod(0o755)
    env['PATH'] = str(shim) + os.pathsep + env.get('PATH', '')
    ubt += ' -OverrideBuildEnvironment -CompilerArguments="-Wno-deprecated-literal-operator -fno-access-control"'
ubt += ' -NoHotReload'
archive = project / 'Build/Mac-Walkthrough-Staging'
current = project / 'Build/Mac-Walkthrough'
log = work / 'package.log'
command = [str(engine / 'Build/BatchFiles/RunUAT.sh'), 'BuildCookRun',
           '-project=' + str(project / 'HumanFishing.uproject'), '-noP4', '-unattended',
           '-platform=Mac', '-clientconfig=Development', '-build', '-cook', '-stage',
           '-pak', '-archive', '-archivedirectory=' + str(archive), '-nodebuginfo',
           '-nocompileeditor', '-utf8output', '-UbtArgs=' + ubt]
print('Package log:', log, '\nOutput:', archive, flush=True)
with log.open('w') as stream:
    process = subprocess.Popen(command, cwd=project, env=env, stdout=stream, stderr=subprocess.STDOUT)
    optional_signing = {}
    while process.poll() is None:
        # UE 5.2 first signs ad-hoc, then optionally tries a Developer ID. A
        # local coursework build needs no certificate or keychain interaction.
        # Bound only that optional step, and only inside this task's process tree.
        rows = subprocess.check_output(['ps','-axo','pid=,ppid=,args='],text=True).splitlines()
        entries = {}
        for row in rows:
            values=row.strip().split(None,2)
            if len(values)==3: entries[int(values[0])]=(int(values[1]),values[2])
        descendants={process.pid}
        for _ in range(12):
            expanded=descendants|{pid for pid,(parent,_) in entries.items() if parent in descendants}
            if expanded==descendants:break
            descendants=expanded
        for pid in descendants:
            args=entries.get(pid,(0,''))[1]
            if args and Path(args.split(None,1)[0]).name=='codesign' and 'Developer ID Application' in args:
                since=optional_signing.setdefault(pid,time.monotonic())
                if time.monotonic()-since>5:
                    try:os.kill(pid,signal.SIGTERM)
                    except ProcessLookupError:pass
        time.sleep(1)
    result = subprocess.CompletedProcess(command,process.returncode)
print('\n'.join(log.read_text(errors='replace').splitlines()[-30:]), flush=True)
if result.returncode == 0:
    app = archive / 'HumanFishing.app'
    subprocess.run(['/usr/bin/codesign','--force','--sign','-',str(app)],check=True)
    startup_log = work / 'startup.log'
    subprocess.run([str(app / 'Contents/MacOS/HumanFishing'), '-NullRHI', '-unattended',
                    '-nosound', '-nosplash', '-UserDir=/private/tmp/humanfishing-package-smoke-profile',
                    '-ExecCmds=quit', '-abslog=' + str(startup_log)],
                   stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT, check=True, timeout=90)
    previous = project / 'Build/.Mac-Walkthrough-previous'
    if previous.exists(): shutil.rmtree(previous)
    if current.exists(): current.rename(previous)
    try: archive.rename(current)
    except Exception:
        if previous.exists(): previous.rename(current)
        raise
    if previous.exists(): shutil.rmtree(previous)
    print('Ready:', current / 'HumanFishing.app', flush=True)
raise SystemExit(result.returncode)
