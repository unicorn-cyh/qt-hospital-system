import zipfile, sys, os
src, dst = sys.argv[1], sys.argv[2]
os.makedirs(dst, exist_ok=True)
with zipfile.ZipFile(src) as z:
    z.extractall(dst)
    for n in z.namelist():
        print(n, z.getinfo(n).file_size)
