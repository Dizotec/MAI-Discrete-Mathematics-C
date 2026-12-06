#include <stdio.h>
#include <math.h>

int phi(int n);

int mod_pow(unsigned int a , unsigned int degree, int m ) {
    long long result = 1 % m  ;
    while (degree !=0) {
        if (degree % 2 !=0) {

            result = (   result * a ) %m ;
        }
     
        a = (a * a ) % m; 
        degree /= 2 ;
    }
    if (degree == 0) return result;
    else return result *a;
}
int gcd(int a , int b) {
    if (a < 0 || b < 0) {
        return -1;
    }
    else {
        int tmp;
        while (b !=0) {
            tmp = a % b ;
            a = b;
            b = tmp  ;
            
        }
        return a;
    }
    
}
int moebius(int n) {
    if (n == 1) return 1;
    int result = 1;
    for (int i = 2 ; i <= pow(n,0.5); i++){
        if (n % i == 0) {
            if ((n / i ) % i == 0) {
                return 0;
            }
            else {
                n /= i;
                result = -result;
            }
        }
    }   
    if (n > 1) result = -result;
    return result;
}
int Karmichael(int n ){
    if (n == 1) return 1;

    int limit = phi(n);
    for (int k = 1; k <= limit; k++) {
        int flag = 1;
        for (int a = 1; a < n; a++) {
            if (gcd(a, n) == 1 && mod_pow(a, k, n) != 1) {
                flag = 0;
                break;
            }
        }
        if (flag) return k;
    }

    return -1;
}
int quantity_divs(int n){
    int count = 0;
      for (int i = 1 ; i <= pow(n,0.5); i++){
        if (n % i == 0) {
            count +=1;
            if (i != n/i) count += 1;
        }
    } 
    return count;   
}
int is_prime(int x ){
    if (x < 2 ) return 0;
    for (int i = 2 ; i <= pow(x,0.5);i++) {
        if (x % i == 0) {
            return 0;
        }
    }
    return 1;
}
int quantity_of_simple_divs(int n){
    int count = 0;
      for (int i = 1 ; i <= pow(n,0.5); i++){
            if (n % i == 0) {
                if (is_prime(i)) count++;
                if (i != n / i && is_prime(n / i)) count++;
            }
        
    } 
    return count;   
}
int sum_of_divs(int n){
    int sum = 0;
      for (int i = 1; i <= pow(n,0.5); i++){
        if (n % i == 0 ) {
            sum +=i;
            if (i != n/i) sum += n/i;
        }
    } 
    return sum;   
}
int phi( int n ){
    int k =0;
    for (int i = 1 ; i<= n; i++) {
        if (gcd(i,n) == 1) k++;
    }
    return k;
}
double mangoldt(int n){
    if (n == 1) return 0;
    for (int i = 2 ; i <= pow(n,0.5); i++) {
        if (n % i != 0) continue;
        while (n %i ==0 ) {
            n/=i;
        }
        if (n ==1 ) return log(i);
        if (n > 1) return 0;
    }
    return log(n);
}
int main(){
    int n = 12;

    printf("n = %d\n",n);
    printf("Mobius: %d\n",moebius(n));
    printf("Quantity of divisors: %d\n",quantity_divs(n));
    printf("Euler: %d\n",phi(n));
    printf("Sum of divisors: %d\n",sum_of_divs(n));
    printf("Quantity of prime divisors: %d\n",quantity_of_simple_divs(n));
    printf("Carmichael: %d\n",Karmichael(n));
    printf("Mangoldt: %g\n",mangoldt(n));
    printf("Mangoldt (8): %g\n",mangoldt(8));

    return 0;
}