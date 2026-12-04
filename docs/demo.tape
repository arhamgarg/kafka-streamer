Output docs/demo.gif

Set Shell "bash"
Set FontSize 16
Set Width 1100
Set Height 720
Set Padding 20
Set TypingSpeed 40ms

Hide
Type "timeout -s INT 10 ./src/consumer -t warmup > /dev/null 2>&1; clear"
Enter
Sleep 11s
Show

Type "./src/producer"
Enter
Sleep 2s
Type "./src/consumer"
Enter
Sleep 2s
Ctrl+C
Sleep 2s
