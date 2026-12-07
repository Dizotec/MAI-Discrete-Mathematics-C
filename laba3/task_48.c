#include <stdio.h>
#include <math.h>
int is_prime(int n) {
    if (n < 2) return 0;

    for (int i = 2; i <= n / i; i++) {
        if (n % i == 0) return 0;
    }

    return 1;
}
// sum 
double dzeta_var_1(double eps, double s){

    double result = 0;
    for (int i = 1 ; ; i++) {
        result+= 1.0 / (pow(i,s));
        if (pow(i,1.0-s) / (s-1.0) <=eps){
            return result;
        }
    }
    return result ;
}
// mupltiplication 
double dzeta_var_2(double eps, double s){

    double result = 1;
    for (int i = 2 ; ; i++) {
        if (is_prime(i)) result *= 1.0 / (1.0 - pow(i,-s));
        if (pow(i,1.0-s) / (s-1.0) <=eps) return result;
        
    }
    return result ;
}

int main(){
    printf("%lf\n",dzeta_var_1(0.001,2.0));
    printf("%lf",dzeta_var_2(0.001,2.0));
    return 0;
}