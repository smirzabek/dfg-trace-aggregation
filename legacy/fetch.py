"""Retrieve the catalogued XES byte streams or check an existing local copy."""
from pathlib import Path
import argparse, hashlib, json, urllib.request, shutil, tempfile
def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("destination",type=Path)
    dest=parser.parse_args().destination
    catalog=json.loads((Path(__file__).resolve().parent/"v13/catalog.json").read_text())
    dest.mkdir(exist_ok=True, parents=True)
    for tag,meta in catalog.items():
        path=dest/(tag+".xes")
        if path.exists():
            with path.open('rb') as f: got=hashlib.file_digest(f,"sha256").hexdigest()
            if got!=meta["sha256"]:raise ValueError(f"Unexpected existing contents for {tag}")
        else:
            with tempfile.TemporaryDirectory(dir=dest) as folder:
                tmp=Path(folder)/"download"
                with urllib.request.urlopen(meta["url"],timeout=200) as f,tmp.open("wb") as out:
                    shutil.copyfileobj(f,out)
                with tmp.open("rb") as f:got=hashlib.file_digest(f,"sha256").hexdigest()
                if got!=meta["sha256"]:raise ValueError(f"Unexpected version for {tag}")
                tmp.rename(path)
        print(tag, "SHA-256 OK", flush=True)
if __name__=="__main__":main()
