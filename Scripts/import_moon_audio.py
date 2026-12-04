"""Import only the prepared catalog and refreshed single-owner coin cues."""
from pathlib import Path
exec(compile((Path(__file__).parent/'import_audio.py').read_text(),'import_audio.py','exec'))
