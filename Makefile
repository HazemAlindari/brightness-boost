CC      ?= clang
CFLAGS  ?= -O2 -Wall
AGENT   := com.brightness-boost.follower
PLIST   := $(HOME)/Library/LaunchAgents/$(AGENT).plist
TOOLS   := cb ds dumpstr ior ioset smc watch
BIN     := tools/bin

.PHONY: all tools clean install-agent uninstall-agent

all: boost

boost: boost.c
	$(CC) $(CFLAGS) -framework IOKit -framework CoreFoundation -framework CoreGraphics -o $@ $<

tools: $(addprefix $(BIN)/,$(TOOLS))

$(BIN):
	mkdir -p $(BIN)

$(BIN)/cb: tools/cb.m | $(BIN)
	$(CC) -fobjc-arc -framework Foundation -o $@ $<
$(BIN)/ior: tools/ior.m | $(BIN)
	$(CC) -fobjc-arc -framework Foundation -lIOReport -o $@ $<
$(BIN)/ds: tools/ds.c | $(BIN)
	$(CC) -F/System/Library/PrivateFrameworks -framework DisplayServices -framework CoreGraphics -o $@ $<
$(BIN)/dumpstr: tools/dumpstr.c | $(BIN)
	$(CC) -o $@ $<
$(BIN)/ioset: tools/ioset.c | $(BIN)
	$(CC) -framework IOKit -framework CoreFoundation -o $@ $<
$(BIN)/smc: tools/smc.c | $(BIN)
	$(CC) -framework IOKit -o $@ $<
$(BIN)/watch: tools/watch.c | $(BIN)
	$(CC) -framework IOKit -framework CoreFoundation -o $@ $<

# Start the follower at every login. Stop any running helper first: replacing the
# binary under a running process can get that process killed.
install-agent: boost
	mkdir -p $(HOME)/Library/LaunchAgents
	sed 's#__BOOST_PATH__#$(CURDIR)/boost#' launchd/$(AGENT).plist.template > $(PLIST)
	-launchctl bootout gui/$$(id -u)/$(AGENT) 2>/dev/null
	launchctl bootstrap gui/$$(id -u) $(PLIST)

uninstall-agent:
	-launchctl bootout gui/$$(id -u)/$(AGENT) 2>/dev/null
	rm -f $(PLIST)

clean:
	rm -rf boost $(BIN)
