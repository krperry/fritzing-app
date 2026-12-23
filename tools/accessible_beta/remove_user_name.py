"""Takes the name of this computer's user out of the files for testers.

The parts database and some libraries hold paths from where they were made.
Fritzing does not need those paths: it makes the subpart files again.
Usage: remove_user_name.py STAGE_FOLDER
"""
import getpass
import pathlib
import sqlite3
import sys

stage = pathlib.Path(sys.argv[1])
user = getpass.getuser()
same_length = ("builder" * 10)[: len(user)]

database = sqlite3.connect(stage / "fritzing-parts" / "parts.db")
with database:
    database.execute(
        "update parts set path = replace(path, ?, '/Users/builder/') where path like '%/partfactory/%'",
        (f"/Users/{user}/",))
database.execute("vacuum")
database.close()

for library in [*stage.rglob("*.dll"), *stage.glob("*.exe")]:
    data = library.read_bytes()
    clean = data
    for encoding in ("ascii", "utf-16-le"):
        for slash in "\\/":
            clean = clean.replace(f"{slash}Users{slash}{user}{slash}".encode(encoding),
                                  f"{slash}Users{slash}{same_length}{slash}".encode(encoding))
    if clean != data:
        library.write_bytes(clean)

name = user.lower()
left = [str(file) for file in stage.rglob("*") if file.is_file()
        and any(name.encode(encoding) in file.read_bytes().lower() for encoding in ("ascii", "utf-16-le"))]
if left:
    sys.exit("The user name is still in: " + ", ".join(left))
