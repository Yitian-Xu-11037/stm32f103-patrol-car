from pathlib import Path
import os, subprocess, hashlib
os.chdir(Path(__file__).resolve().parent)
b=Path(os.environ.get("ARMCLANG_BIN",r"D:\STM32\Keil_v5\ARM\ARMCLANG\bin"))
def run(tool,*args):
    subprocess.run([str(b/(tool+".exe")),*args],check=True)
p=Path("build")
p.mkdir(exist_ok=True)
run("armclang","--target=arm-arm-none-eabi","-mcpu=cortex-m3","-Oz","-Wall","-ffreestanding","-c","motor_v13.c","-o","build/v13.o")
run("armlink","build/v13.o","--ro-base=0x08000000","--first=v13.o(RESET)","--entry=reset","--no_scanlib","-o","build/v13.axf")
for fmt,ext in [("--bin","bin"),("--i32combined","hex")]:
    run("fromelf",fmt,"--output=build/v13."+ext,"build/v13.axf")
data=(p/"v13.hex").read_bytes()
print("SHA256",hashlib.sha256(data).hexdigest())
print("Original V13 HEX identical:",data==Path("motor_v13.hex").read_bytes())
