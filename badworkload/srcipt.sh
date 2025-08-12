#!/bin/sh

n=1200000
b=50000
x=5000000

# uniform data
s=100
d=100
output_file="workload4.txt"

r=50
echo "new configuration r=50" >> $output_file

for i in $(seq 1 2)
do
	for a in 1 2 4
	do
		if [ $a -eq 1 ]; then
			./buffermanager -b $b -n $n -x $x -s $s -d $d -r $r -a $a --simulation_on_disk >> $output_file
		else
			./buffermanager -b $b -n $n -x $x -s $s -d $d -r $r -a $a --simulation_on_disk --use_same_work_load >> $output_file
		fi
		echo "" >> $output_file
		sleep 3
	done
	echo "" >> $output_file
done


r=90
echo "new configuration r=90" >> $output_file

for i in $(seq 1 2)
do
	for a in 1 2 4
	do
		if [ $a -eq 1 ]; then
			./buffermanager -b $b -n $n -x $x -s $s -d $d -r $r -a $a --simulation_on_disk >> $output_file
		else
			./buffermanager -b $b -n $n -x $x -s $s -d $d -r $r -a $a --simulation_on_disk --use_same_work_load >> $output_file
		fi
		echo "" >> $output_file
		sleep 3
	done
	echo "" >> $output_file
done


r=10
echo "new configuration r=10" >> $output_file

for i in $(seq 1 2)
do
	for a in 1 2 4
	do
		if [ $a -eq 1 ]; then
			./buffermanager -b $b -n $n -x $x -s $s -d $d -r $r -a $a --simulation_on_disk >> $output_file
		else
			./buffermanager -b $b -n $n -x $x -s $s -d $d -r $r -a $a --simulation_on_disk --use_same_work_load >> $output_file
		fi
		echo "" >> $output_file
		sleep 3
	done
	echo "" >> $output_file
done