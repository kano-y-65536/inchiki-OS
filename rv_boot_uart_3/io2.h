void init_io(void);

void putbyte(char ch);

void putline(const char *s);

void putnline(const char *s,int size);

void putnum(unsigned val);

void putdec(unsigned val);

void _puthex(unsigned val, int len);

#define puthex(v)   _puthex(v, 8)

unsigned getbyte();

unsigned getint();

void init_mtimer();

void start_mtimer(int msec);

void hwio(struct pipe *in,struct pipe *out);