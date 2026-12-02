#include <stdio.h>
#include <unistd.h>

int main(int argc, char * argv[]) {
    int i=0;
    while(1) {
	usleep(1000);
	i++;
    }
    return 0 ;
}
