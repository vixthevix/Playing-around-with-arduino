import sys
import subprocess
from pathlib import Path

# --- Configuration ---
MCU = "atmega328p"
F_CPU = "16000000UL"
BAUD = "115200"
PROGRAMMER = "arduino"
PORT = "/dev/ttyUSB0"

# 1. Setup Paths
# Path(__file__) gets the location of this script.
# .parent gives us the 'arduino' folder regardless of where you run the command from.
BASE_DIR = Path(__file__).parent.absolute()
VKERNEL_DIR = BASE_DIR / "vkernel"

# 2. Get User Input
if len(sys.argv) < 2:
    print("Error: Please provide a task name.")
    print("Usage: python3 build.py <task_name>")
    sys.exit(1)

task_name = sys.argv[1]
TASK_DIR = BASE_DIR / task_name
main_src = TASK_DIR / f"{task_name}.c"

# Check if task exists
if not main_src.exists():
    print(f"Error: Could not find {main_src}")
    sys.exit(1)

print(f"--- Building Project: {task_name} ---")

# 3. Compilation Helper Function
object_files = []

def compile_file(source_path):
    """Compiles a single C or ASM file into an Object (.o) file."""
    
    # Create .o path in the same folder as the source
    obj_path = source_path.with_suffix(".o")
    object_files.append(str(obj_path))
    
    # Base command
    cmd = ["avr-gcc", f"-mmcu={MCU}", "-c", "-o", str(obj_path), str(source_path)]
    
    # Add specific flags based on file type
    if source_path.suffix == ".c":
        # C files need optimization and clock definition
        cmd[1:1] = ["-Os", f"-DF_CPU={F_CPU}"]
    elif source_path.suffix == ".s":
        # Assembly files usually just need the MCU
        pass
        
    print(f"Compiling: {source_path.name}")
    
    # subprocess.run is safer than os.system. 
    # check=True stops the script immediately if GCC errors out.
    try:
        subprocess.run(cmd, check=True)
    except subprocess.CalledProcessError:
        print(f"!!! Compilation Failed: {source_path.name} !!!")
        sys.exit(1)

# 4. Compile VKernel (All .c and .s files)
# iterdir() loops through files in the folder
if VKERNEL_DIR.exists():
    for file in VKERNEL_DIR.iterdir():
        if file.suffix in [".c", ".s"]:
            compile_file(file)
else:
    print("Warning: 'vkernel' directory not found.")

# 5. Compile Main Task
compile_file(main_src)

# 6. Link Everything (Create .elf)
elf_path = TASK_DIR / f"{task_name}.elf"
print("Linking...")

# Link command: avr-gcc -mmcu=... file1.o file2.o ... -o main.elf
link_cmd = ["avr-gcc", f"-mmcu={MCU}"] + object_files + ["-o", str(elf_path)]

try:
    subprocess.run(link_cmd, check=True)
except subprocess.CalledProcessError:
    print("!!! Linking Failed !!!")
    sys.exit(1)

# 7. Create Hex (Create .hex)
hex_path = TASK_DIR / f"{task_name}.hex"
print("Generating HEX...")
objcopy_cmd = ["avr-objcopy", "-O", "ihex", "-R", ".eeprom", str(elf_path), str(hex_path)]
subprocess.run(objcopy_cmd, check=True)

print(f"\nBuild Successful! Output: {hex_path}")

# 8. Upload
response = input("Do you wish to upload to the Arduino? (y/n) ").strip().lower()

if response == 'y':
    print("Uploading...")
    upload_cmd = [
        "avrdude",
        "-p", MCU,
        "-c", PROGRAMMER,
        "-P", PORT,
        "-b", BAUD,
        "-D",
        "-U", f"flash:w:{hex_path}:i"
    ]
    try:
        subprocess.run(upload_cmd, check=True)
        print("\n--- Upload Complete ---")
    except subprocess.CalledProcessError:
        print("\n!!! Upload Failed !!!")
else:
    print("Skipping upload.")
