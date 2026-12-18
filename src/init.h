#ifndef FPACM_INIT
#define FPACM_INIT

#define vector_add2(vec_addr, a, b) \
	do {                            \
		vector_add(vec_addr, a);    \
		vector_add(vec_addr, b);    \
	} while (0)
#define vector_add3(vec_addr, a, b, c) \
	do {                               \
		vector_add(vec_addr, a);       \
		vector_add(vec_addr, b);       \
		vector_add(vec_addr, c);       \
	} while (0)
#define vector_add4(vec_addr, a, b, c, d) \
	do {                                  \
		vector_add(vec_addr, a);          \
		vector_add(vec_addr, b);          \
		vector_add(vec_addr, c);          \
		vector_add(vec_addr, d);          \
	} while (0)
#define vector_add5(vec_addr, a, b, c, d, e) \
	do {                                     \
		vector_add(vec_addr, a);             \
		vector_add(vec_addr, b);             \
		vector_add(vec_addr, c);             \
		vector_add(vec_addr, d);             \
		vector_add(vec_addr, e);             \
	} while (0)
#define vector_add6(vec_addr, a, b, c, d, e, f) \
	do {                                        \
		vector_add(vec_addr, a);                \
		vector_add(vec_addr, b);                \
		vector_add(vec_addr, c);                \
		vector_add(vec_addr, d);                \
		vector_add(vec_addr, e);                \
		vector_add(vec_addr, f);                \
	} while (0)

void  initializerepos();
char* getRepoName(const char* repo);
void  removerepo(char* url, char* branch);
void  registerrepo(char* url, char* branch);

#endif
