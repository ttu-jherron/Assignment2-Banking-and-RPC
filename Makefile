CXX      := g++
CC       := cc
CXXFLAGS := -std=c++17 -O2 -I/usr/include/tirpc -Icommon -Imiddleware -Ibank1 -Ibank2
CFLAGS   := -O2 -I/usr/include/tirpc -Icommon -Imiddleware -Ibank1 -Ibank2
LDFLAGS  := -ltirpc -lnsl -lsqlite3


# Binaries
VB_SERVER    := middleware/vb_server
B1_SERVER    := bank1/bank1_server
B2_SERVER    := bank2/bank2_server
CLIENT_BIN   := client/client

all: $(VB_SERVER) $(B1_SERVER) $(B2_SERVER) $(CLIENT_BIN)

# --- Virtual Bank ---
middleware/virtual_bank.h: middleware/virtual_bank.x
	cd middleware && rpcgen -N -C virtual_bank.x

middleware/virtual_bank_svc.o: middleware/virtual_bank_svc.c middleware/virtual_bank.h
	$(CC) $(CFLAGS) -c -o $@ $<

middleware/virtual_bank_xdr.o: middleware/virtual_bank_xdr.c middleware/virtual_bank.h
	$(CC) $(CFLAGS) -c -o $@ $<

middleware/vb_proc.o: middleware/vb_proc.cpp middleware/virtual_bank.h
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(VB_SERVER): middleware/virtual_bank_svc.o middleware/virtual_bank_xdr.o middleware/vb_proc.o \
              bank1/bank1_clnt.o bank1/bank1_xdr.o \
              bank2/bank2_clnt.o bank2/bank2_xdr.o
	$(CXX) -o $@ $^ $(LDFLAGS)

# --- Bank1 ---
bank1/bank1.h: bank1/bank1.x
	cd bank1 && rpcgen -N -C bank1.x

bank1/bank1_svc.o: bank1/bank1_svc.c bank1/bank1.h
	$(CC) $(CFLAGS) -c -o $@ $<

bank1/bank1_xdr.o: bank1/bank1_xdr.c bank1/bank1.h
	$(CC) $(CFLAGS) -c -o $@ $<

bank1/bank1_proc.o: bank1/bank1_proc.cpp bank1/bank1.h
	$(CXX) $(CXXFLAGS) -c -o $@ $<

bank1/bank1_clnt.o: bank1/bank1_clnt.c bank1/bank1.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(B1_SERVER): bank1/bank1_svc.o bank1/bank1_xdr.o bank1/bank1_proc.o
	$(CXX) -o $@ $^ $(LDFLAGS)

# --- Bank2 ---
bank2/bank2.h: bank2/bank2.x
	cd bank2 && rpcgen -N -C bank2.x

bank2/bank2_svc.o: bank2/bank2_svc.c bank2/bank2.h
	$(CC) $(CFLAGS) -c -o $@ $<

bank2/bank2_xdr.o: bank2/bank2_xdr.c bank2/bank2.h
	$(CC) $(CFLAGS) -c -o $@ $<

bank2/bank2_proc.o: bank2/bank2_proc.cpp bank2/bank2.h
	$(CXX) $(CXXFLAGS) -c -o $@ $<

bank2/bank2_clnt.o: bank2/bank2_clnt.c bank2/bank2.h
	$(CC) $(CFLAGS) -c -o $@ $<

$(B2_SERVER): bank2/bank2_svc.o bank2/bank2_xdr.o bank2/bank2_proc.o
	$(CXX) -o $@ $^ $(LDFLAGS)

# --- Client ---
middleware/virtual_bank_clnt.o: middleware/virtual_bank_clnt.c middleware/virtual_bank.h
	$(CC) $(CFLAGS) -c -o $@ $<

client/main.o: client/main.cpp middleware/virtual_bank.h
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(CLIENT_BIN): client/main.o middleware/virtual_bank_clnt.o middleware/virtual_bank_xdr.o
	$(CXX) -o $@ $^ $(LDFLAGS)

clean:
	rm -f middleware/*.o bank1/*.o bank2/*.o client/*.o
	rm -f $(VB_SERVER) $(B1_SERVER) $(B2_SERVER) $(CLIENT_BIN)

.PHONY: all clean
