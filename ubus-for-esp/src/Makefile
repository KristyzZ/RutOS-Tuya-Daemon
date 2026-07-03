BIN := ubus-for-esp

CFLAGS += -Wall -Wextra -I./includes 
LDLIBS := -lubox -lubus -lserialport -lblobmsg_json
LDFLAGS := -L../lib/lib -L../lib/libserialport/.libs -Wl,-rpath,'$$ORIGIN/lib/lib' -Wl,-rpath,'$$ORIGIN/lib/libserialport/.libs'

SRCS := $(wildcard *.c)
OBJS := $(SRCS:.c=.o)
DEPS := $(OBJS:.o=.d)

.PHONY: all clean

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS) $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -f $(BIN) $(OBJS) $(DEPS)

-include $(DEPS)