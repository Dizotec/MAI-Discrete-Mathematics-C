#include <stdio.h> 
#include <stdlib.h> 
void sieve_phi(int N , int *phi, int * mu , int * tau) {
    for (int i = 1 ; i <=N ; i++) {
        phi[i] = i;
        mu[i] =1 ;
        tau[i] =1 ;
    }
    for (int p =2 ; p <= N; p++) {
        if (phi[p]==p){
            for (int n = p ;n <=N; n+=p) {
                phi[n] -= phi[n]/p; // phi 
                // mu 
                if ((n/p) % p==0){
                    mu[n] = 0;
                }
                else mu[n] = -mu[n];
                // tau 
                int tmp = n ;
                int degree = 0;
                while (tmp %p == 0) {
                    tmp /= p;
                    degree++;
                }
                tau[n] *= (degree+1);
            }
        }
    }
    return;
}
int main (){
    const int N = 10000000; 
    int * phi = malloc(sizeof(int) * (N+1));
    int * mu = malloc(sizeof(int) * (N+1));
    int * tau = malloc(sizeof(int) * (N+1));
    if (phi == NULL || mu == NULL || tau == NULL) {
        printf("Memory allocation error");
        free(phi);
        free(mu);
        free(tau);
        return -1;
    }
    sieve_phi(N,phi,mu,tau);
    
    printf("%d %d %d\n",phi[1],phi[12],phi[13]);
    printf("%d %d %d\n",mu[1],mu[12],mu[13]);
    printf("%d %d %d\n",tau[1],tau[12],tau[13]);
    free(phi);
    free(mu);
    free(tau);
    return 0;
}