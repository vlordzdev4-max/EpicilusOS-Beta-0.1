// scheduler.c

#include "Scheduler.h"

static Task tasks[MAX_TASKS];

static int task_count = 0;
static int current_task = -1;



void scheduler_init()
{
	task_count = 0;
	current_task = -1;

	for (int i = 0; i < MAX_TASKS; i++)
	{
		taks[i].id = -1;
		taks[i].state = TASK_FINISHED;
		tasks[i].entry = 0;
	}
}



int task_create(void(*funciton)(void))
{
	if (task_count >= MAX_TASKS)
		return -1;

	tasks[task_count].id = task_count;
	tasks[task_count].state = TASK_READY;
	tasks[task_count].entry = function;

	task_count++;

	return task_count - 1;
}

void scheduler_next()
{
	if (task_count == 0)
		return;


	current_task++;


	if (current_task >= task_count)
		current_task = 0;


	if (tasks[current_task].state == TASK_READY)
	{
		tasks[current_task].state = TASK_RUNNING;

		tasks[current_task].entry();


		tasks[current_task].state = TASK_FINISHED;
	}
}



void scheduler_run()
{
	while (1)
	{
		scheduler_next();
	}
}

