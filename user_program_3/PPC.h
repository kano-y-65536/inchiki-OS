#define UNUSED 0
#define UNLOADED 1
#define LOADED 2
#define READY 3
#define RUNNING 4
#define WAITING 5
#define NONBLOCKING_INPUT 6
#define STOPPED 7
#define DONE 8

int PPC_make_process();
int PPC_delete_process(unsigned int tpid);
int PPC_get_processstatus(unsigned int tpid);
int PPC_set_processstatus(unsigned int tpid,unsigned int status);
int PPC_get_stdin(unsigned int tpid);
int PPC_set_stdin(unsigned int tpid,unsigned int pipeid);
int PPC_get_stdout(unsigned int tpid);
int PPC_set_stdout(unsigned int tpid,unsigned int pipeid);
int PPC_load_program(unsigned int tpid);

int PPC_make_pipe();
int PPC_delete_pipe(unsigned int pipeid);

