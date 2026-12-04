#!/usr/bin/env python3
"""UE 5.2.1 Win64 Shipping release. Run on Windows, never copies player saves."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from datetime import datetime, timezone


def commands(project, engine, archive, stage, compiler=None):
    ubt = [] if not compiler else ['-CompilerVersion=' + compiler]
    editor = [str(engine/'Engine/Build/BatchFiles/Build.bat'), 'UnrealEditor', 'Win64',
              'Development', '-Project=' + str(project/'HumanFishing.uproject'),
              '-WaitMutex', '-NoHotReloadFromIDE'] + ubt
    package = [str(engine/'Engine/Build/BatchFiles/RunUAT.bat'), 'BuildCookRun',
               '-project=' + str(project/'HumanFishing.uproject'), '-noP4', '-unattended',
               '-platform=Win64', '-clientconfig=Shipping', '-build', '-cook', '-stage',
               '-pak', '-prereqs', '-archive', '-nodebuginfo', '-nocompileeditor',
               '-archivedirectory=' + str(archive), '-stagingdirectory=' + str(stage),
               '-utf8output']
    if compiler:
        package.append('-UbtArgs=-CompilerVersion=' + compiler)
    return editor, package


def check_release(root):
    """Reject unexpected profiles instead of shipping or deleting them."""
    forbidden = {'saved', 'savegames', 'validation', 'walkthroughbackups'}
    bad = [str(p.relative_to(root)) for p in root.rglob('*') if p.is_file() and
           (p.suffix.lower() in {'.sav', '.pdb', '.dmp'} or
            forbidden.intersection(part.lower() for part in p.relative_to(root).parts))]
    if bad:
        raise RuntimeError('Release contains profile/debug files: ' + ', '.join(bad[:12]))
    exes = list(root.rglob('HumanFishing.exe'))
    if not exes or not list(root.rglob('*.pak')):
        raise RuntimeError('Expected HumanFishing.exe and cooked game .pak were not produced.')
    return min(exes, key=lambda p: len(p.parts))


def run(command, project, log):
    # Windows may launch batch files through cmd.exe even with shell=False.
    # Accept ordinary Unicode/space-containing paths, but no shell operators.
    for arg in command:
        if any(c in arg for c in '\r\n&|<>^%!'):
            raise RuntimeError('Move the project/engine to a path without shell operators.')
    print('Running:', command[0], '\nLog:', log, flush=True)
    with log.open('w', encoding='utf-8') as output:
        result = subprocess.run(command, cwd=project, stdout=output, stderr=subprocess.STDOUT)
    if result.returncode:
        print('\n'.join(log.read_text(encoding='utf-8', errors='replace').splitlines()[-50:]))
        raise RuntimeError('Build failed; see ' + str(log))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--engine-root', default=os.environ.get('UE_ROOT', r'C:\Program Files\Epic Games\UE_5.2'))
    parser.add_argument('--compiler-version', help='Optional installed MSVC version; UE 5.2 prefers 14.34.31933.')
    parser.add_argument('--dry-run', action='store_true', help='Print the plan; does not build or claim a playable release.')
    args = parser.parse_args()
    if args.compiler_version and not re.fullmatch(r'14\.\d+\.\d+', args.compiler_version):
        parser.error('Expected a version such as 14.34.31933')
    project = Path(__file__).resolve().parents[1]
    engine = Path(args.engine_root).resolve()
    stamp = datetime.now(timezone.utc).strftime('%Y%m%d-%H%M%S')
    archive = project/'Build/Windows-Releases'/stamp
    stage = project/'Build/Windows-Staging'/stamp
    logs = project/'Saved/WindowsPackageLogs'/stamp
    editor, package = commands(project, engine, archive, stage, args.compiler_version)
    if args.dry_run:
        print(json.dumps({'host_required': 'Windows x64', 'engine_required': '5.2.1',
                          'configuration': 'Shipping', 'demo_saves': False,
                          'editor': editor, 'package': package}, indent=2))
        return
    if os.name != 'nt':
        parser.error('A Windows build host is required; no Windows executable was generated.')
    version = json.loads((engine/'Engine/Build/Build.version').read_text(encoding='utf-8'))
    if tuple(version[k] for k in ('MajorVersion', 'MinorVersion', 'PatchVersion')) != (5, 2, 1):
        parser.error('Use Unreal Engine 5.2.1 to match the project assets and plugins.')
    for batch in (editor[0], package[0]):
        if not Path(batch).is_file():
            parser.error('Missing Windows Unreal build tool: ' + batch)
    logs.mkdir(parents=True, exist_ok=False)
    # Source plugin is compiled locally for Windows; Mac binaries are not reused.
    run(editor, project, logs/'editor-build.log')
    run(package, project, logs/'package.log')
    executable = check_release(archive)
    # Test with an empty temporary profile outside the release tree. Normal
    # Windows player saves are never seeded, copied, reset or removed.
    with tempfile.TemporaryDirectory(prefix='humanfishing-release-check-') as profile:
        startup = [str(executable), '-unattended', '-NullRHI', '-nosound', '-nosplash',
                   '-benchmark', '-seconds=5', '-UserDir=' + profile]
        result = subprocess.run(startup, cwd=executable.parent, timeout=90)
        if result.returncode:
            raise RuntimeError('Shipping executable failed its isolated startup check.')
    check_release(archive)
    (archive/'BUILD_INFO.txt').write_text(
        'Human Fishing | UE 5.2.1 | Windows x64 | Shipping\n'
        'No save games or demo profiles are included.\n'
        'Start HumanFishing.exe. On a fresh Windows profile, all save slots are empty.\n', encoding='utf-8')
    zip_path = Path(shutil.make_archive(str(archive)+'-HumanFishing-Windows', 'zip', archive))
    print('READY:', executable, '\nZIP:', zip_path, '\nNo demo saves included.', flush=True)


if __name__ == '__main__':
    main()
