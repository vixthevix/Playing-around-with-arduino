import os
import sys

mainFile = sys.argv[1]

print(f"Building {mainFile}...")

#assuming that the name of each main file is the same as the folder,
#we can get our main path

mainPath = f"/home/vixthevix/Documents/personal/code/arduino/{mainFile}/"

DEV = "/dev/ttyUSB0"

OLDBRATE = "57600"
NEWBRATE = "115200"

#we need to compile all of the assembly files in vkernel

#first store the root path of vkernel

vkernelPath = "/home/vixthevix/Documents/personal/code/arduino/vkernel/"

#first jump to vkernel

#os.system("cd " + vkernelPath)

vkernelFiles = os.listdir(vkernelPath)
vkernelSourceFiles = []


for file in vkernelFiles:
    if file.endswith(".s") or file.endswith(".c"):
        vkernelSourceFiles.append(file)

#now prepend vkernelpath to each

for file in vkernelSourceFiles:
    file = vkernelPath + file 

#now we need a list similar, only replace .s with .o

vkernelCompiledFiles = []

for file in vkernelSourceFiles:
    vkernelCompiledFiles.append(file.removesuffix('.s') + ".o")

#now assemble stuff

for i in range(0, len(vkernelSourceFiles)):
    os.system(f"avr-gcc -mmcu=atmega328p -c -o {vkernelCompiledFiles[i]} {vkernelSourceFiles[i]}")

#now we have to compile our main program, the link into the .elf with everything else, then the rest should be easy peasy


os.system(f"avr-gcc -Os -DF_CPU=16000000UL -mmcu=atmega328p -c -o {mainPath + mainFile}.o {mainPath + mainFile}.c")

response = input("Building complete! Would you like to transfer to the arduino? (y/n) ")

if response == "y":
    print("Uploading...")

    #create large string consisting of all the vkernel object files

    vkernelCompiledString = ""

    for file in vkernelCompiledFiles:
        vkernelCompiledString += file + " "


    os.system(f"avr-gcc -mmcu=atmega328p {vkernelCompiledString} {mainPath + mainFile}.o -o {mainPath + mainFile}.elf")

    os.system(f"avr-objcopy -O ihex -R .eeprom {mainPath + mainFile}.elf {mainPath + mainFile}.hex")

    os.system(f"avrdude -p atmega328p -c arduino -P {DEV} -b {NEWBRATE} -D -U flash:w:{mainPath + mainFile}.hex:i")





