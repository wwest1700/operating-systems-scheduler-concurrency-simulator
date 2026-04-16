README – Assignment 3 (Part 2)

Part 2 involves simulating multiple TAs marking exams using shared memory and processes.

Part 2(a):
	•	Implemented the basic system with shared memory.
	•	No synchronization was used.
	•	This version shows race conditions: TAs modify rubric lines at the same time and mark the same question simultaneously.

Part 2(b):
	•	Added named semaphores to protect shared memory sections.
	•	Semaphores added for: rubric edits, question marking, exam loading, and printing.
	•	Race conditions are resolved and TAs mark questions safely.
	•	System stops after reaching the sentinel student (9999).

Part 2(c):
	•	Separate write-up explaining the problems in 2(a) and how semaphores in 2(b) fix them.

How to Run:
./part2a <num_TAs> Rubric.txt Exams/.txt
./part2b <num_TAs> Rubric.txt Exams/.txt

Files Included:
	•	part2a.c
	•	part2b.c
	•	Rubric.txt
	•	Exams folder
	•	Part2c write-up
