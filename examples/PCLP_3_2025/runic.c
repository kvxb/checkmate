#include <stdio.h>

int main( ) {
    int x= 5+10 ;
    int y = 20;   
    if(x> 10)
    {
        printf( "x is greater than 10, this is a very long line designed specifically to exceed eighty characters in length to trigger checkstyle error\n" );
    }
    return 0;
}
