OBJS=main.o step_run.o uart_buf.o
SRCS=$(OBJS:%.o=%.c)
CFLAGS=-g -Wall -O1
LDLIBS=
TARGET=rv32_simulator

$(TARGET):$(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $(TARGET) $(OBJS) $(LDLIBS)

run:
	$(CC) $(CFLAGS) $(LDFLAGS) -o $(TARGET) $(OBJS) $(LDLIBS)
	./$(TARGET)

clean:
	rm $(OBJS)