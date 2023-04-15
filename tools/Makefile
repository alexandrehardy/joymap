all: jscal jscal256 jsgetcal jsinfo jsset16 jsset8 jssetcal input_info

jscal: jscal.c
	gcc -o jscal jscal.c
jscal256: jscal256.c
	gcc -o jscal256 jscal256.c
jsgetcal: jsgetcal.c
	gcc -o jsgetcal jsgetcal.c
jsinfo: jsinfo.c
	gcc -o jsinfo jsinfo.c
jsset16: jsset16.c
	gcc -o jsset16 jsset16.c
jsset8: jsset8.c
	gcc -o jsset8 jsset8.c
jssetcal: jssetcal.c
	gcc -o jssetcal jssetcal.c
input_info: input_info.c
	gcc -o input_info input_info.c

clean:
	rm jscal
	rm jscal256
	rm jsgetcal
	rm jsinfo
	rm jsset16
	rm jsset8
	rm jssetcal
	rm input_info
