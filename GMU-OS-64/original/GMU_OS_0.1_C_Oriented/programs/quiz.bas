rem *** GMU OS Interactive Quiz ***
cls
print "=========================================="
print "    GM UNIVERSITY - OS KNOWLEDGE QUIZ"
print "    UE25CS2304 PBL - Developer: Mahi"
print "=========================================="
print ""
score = 0

print "Q1. What architecture mode does GMU OS 0.1 run in?"
print "1. 16-bit Real Mode"
print "2. 64-bit Long Mode"
print "3. Virtual 8086 Mode"
input "Your answer (1-3): " a
if a = 1 then score = score + 1
if a = 1 then print "Correct!" else print "Incorrect! It runs in 16-bit Real Mode."
print ""

print "Q2. What filesystem is used for the floppy disk?"
print "1. NTFS"
print "2. FAT12"
print "3. ext4"
input "Your answer (1-3): " b
if b = 2 then score = score + 1
if b = 2 then print "Correct!" else print "Incorrect! It uses FAT12."
print ""

print "=========================================="
print "QUIZ COMPLETED! Your Score: " ;
print score ;
print " / 2"
print "=========================================="
print "Press any key to exit..."
waitkey k
cls
end
