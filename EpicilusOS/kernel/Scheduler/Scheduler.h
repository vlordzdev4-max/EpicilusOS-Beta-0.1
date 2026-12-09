// scheduler.h

#ifndef SCHEDULER_H
#define SCHEDULER_H

#define MAX_TASKS 16

typedef enum
{
	TASK_READY,
	TASK_RUNNÝNG,
	TASK_FÝNÝSHED
} TaskState;

typedef struct
{
	int id;
	TaskState state;

	void (*entry)(void);
} Task;

void scheduler_init();
int task_create(void(*function)(void));
void scheduler_run();
void scheduler_next();

#endif

