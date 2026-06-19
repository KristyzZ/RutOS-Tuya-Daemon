BIN := tuya-daemon

CFLAGS += -Wall -Wextra -I./includes
LDFLAGS +=
LDLIBS += "-llink_core -largp -lutils_modules -lblobmsg_json -lubox -lubus -luci"

SRC := $(wildcard *.c)
OBJS := $(SRC:.c=.o)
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