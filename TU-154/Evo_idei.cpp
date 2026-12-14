#include <stdio.h>
#include <math.h>
#include <vector>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include "Atmosphere.h"
using namespace std;


class TU_154{
private:
	double mass=98000, max_share_of_capacity=1.1;
	int wing_area=201, number_of_engines=3;
	double Cy01=-0.23, Cy02=-0.06, Cya1=5, Cya2=4, Cx0=0.022, Cxa=0.064, tochka=0.16923; //vziato is ris.3a,3b
	Atmospheric_data ad;
public:
	double daiC(int i){
		switch(i){
		case 1:
			return Cy01;
		case 2:
			return Cy02;
		case 3:
			return Cya1;
		case 4:
			return Cya2;
		case 5:
			return Cx0;
		case 6:
			return Cxa;
		default:
			return 0;
		};
	};
	double dai_dot(){
		return tochka;
	};
	double Mach_number(double V, double h)const{
		return V/ad.Razdacha_na_spawne(h,'s');
	};
	double Velvety_pull(double V, double h) const {
	    double M0=0.3,M1=0.6,M2=0.85;             //vziato is ris.9
	    double M=Mach_number(V,h);
	    double f00=max_share_of_capacity*(88.5-M*(88.5-73.33)/(270/(340.294*3.6))); //vziato is ris.8 a takzhe znachenie skorosti zvuka na urovne moria
	    double f11=max_share_of_capacity*(31.818*(((M-M1)*(M-M2))/0.165)+30.568*(((M-M0)*(M-M2))/-0.075)+30.113*(((M-M0)*(M-M1))/0.1375)); //vziato is ris.9
	    return number_of_engines*1000*(f00+(h/11000.0)*(f11-f00)); //vziato is ris.9
	};
	double fuel_consumption(double V,double h)const{
		double Cp00=0.58, M0=0.3, M1=0.6, M2=0.85; //Cp00 vziato is otkitogo istochnika
		double M=Mach_number(V,h);
		double Cp11=0.65965*(((M-M1)*(M-M2))/0.165)+0.74318*(((M-M0)*(M-M2))/-0.075)+0.79545*(((M-M0)*(M-M1))/0.1375);
		return (Cp00 + (h / 11000.0) * (Cp11 - Cp00)) / 9.80665;

	};
	double aerodynamic_lift_coefficient(double angle)const{
		if(angle<tochka){
			return Cy01+Cya1*angle; //vziato is ris.3a
		}
		else
			return Cy02+Cya2*angle; //vziato is ris.3b
		;
	};
	double drag_coefficient(double angle)const{
		double Cy=aerodynamic_lift_coefficient(angle);
		return Cx0+Cxa*Cy*Cy; //vziato is ris.3b
	};
	double aerodynamic_lift(double h, double V, double angle)const{
		return aerodynamic_lift_coefficient(angle)*ad.Razdacha_na_spawne(h,'d')*V*V/2.0*wing_area;
	};
	double drag_force(double angle,double h, double V)const{
		return drag_coefficient(angle)*ad.Razdacha_na_spawne(h,'d')*V*V/2.0*wing_area;
	};
	void kuss(double m){
		mass-=m;
	};
	double daimiaso(){
		return mass;
	};
	double daikrilo(){
		return wing_area;
	};
};


class Pravilnie_dvizhzhenia{
private:
	double start_velocity=330/3.6, start_altitude=500, finish_velocity=900/3.6, finish_altitude=8000;
	Atmospheric_data newad;
	TU_154 LA;
	int kolvo = (int)1.75*newad.skilki();
	double shag_velocity = (finish_velocity-start_velocity)/(kolvo-1), shag_altitude = (finish_altitude-start_altitude)/(kolvo-1);
	vector<vector<double>> mintime,minrashod, direction_mintime, mass_mintime,  direction_minrashod;
public:
	Pravilnie_dvizhzhenia() {
	        mintime.assign(kolvo, vector<double>(kolvo, 0.0));
	        minrashod.assign(kolvo, vector<double>(kolvo, 0.0));
	        direction_mintime.assign(kolvo, vector<double>(kolvo, 0.0));
	        mass_mintime.assign(kolvo, vector<double>(kolvo, 0.0));
	        direction_minrashod.assign(kolvo, vector<double>(kolvo, 0.0));
	    }
	double q(double V, double h){
		return newad.Razdacha_na_spawne(h,'d')*V*V/2.0;
	};
	double angle_razgon_ili_podiem(double V, double h, double m){
		double angle=((LA.daimiaso()-m)*newad.Razdacha_na_spawne(h,'a')-LA.daiC(1)*q(V,h)*LA.daikrilo())/(LA.Velvety_pull(V,h)+LA.daiC(3)*q(V,h)*LA.daikrilo());
		if(angle>LA.dai_dot()){
			angle=((LA.daimiaso()-m)*newad.Razdacha_na_spawne(h,'a')-LA.daiC(2)*q(V,h)*LA.daikrilo())/(LA.Velvety_pull(V,h)+LA.daiC(4)*q(V,h)*LA.daikrilo());
		};
		if (angle>0.36)return 1e9;
		return angle;
	};
	double time_razgon(double V, double dV, double h, double angle, double m){
		if (angle >= 1e8) return 1e9;
		double t=((LA.daimiaso()-m)*dV)/(LA.Velvety_pull(V,h)*cos(angle)-LA.drag_force(angle,h,V));
		if(t<=0)return 1e9;
		return t;
	};
	double time_podiem(double V, double h, double dh, double angle, double m){
		if (angle >= 1e8) return 1e9;
		double t=(dh)/(V*((LA.Velvety_pull(V,h)*cos(angle)-LA.drag_force(angle,h,V))/((LA.daimiaso()-m)*newad.Razdacha_na_spawne(h,'a'))));
		if(t<=0)return 1e9;
		return t;
	};
	double time_razgon_podiem(double V1, double V2, double h,double dh,double m){
		double costheta=1, Vs=(V2+V1)/2.0, dV=V2-V1, K=dV/dh;
		for(int i=0;i<5;i++){
			double angle=((LA.daimiaso()-m)*newad.Razdacha_na_spawne(h,'a')*costheta-LA.daiC(1)*q(Vs,h)*LA.daikrilo())/(LA.Velvety_pull(Vs,h)+LA.daiC(3)*q(Vs,h)*LA.daikrilo());
			if(angle>LA.dai_dot()){
				angle=((LA.daimiaso()-m)*newad.Razdacha_na_spawne(h,'a')*costheta-LA.daiC(2)*q(Vs,h)*LA.daikrilo())/(LA.Velvety_pull(Vs,h)+LA.daiC(4)*q(Vs,h)*LA.daikrilo());
			};
			if (angle>0.36)return 1e9;
			double sintheta=(LA.Velvety_pull(Vs,h)*cos(angle)-LA.drag_force(angle,h,Vs))/((LA.daimiaso()-m)*(newad.Razdacha_na_spawne(h,'a')+Vs*K));
			if(sintheta<=0||sintheta>=1)return 1e9;
			costheta=sqrt(1.0-sintheta*sintheta);
		};
		double sintheta=sqrt(1-costheta*costheta);
		double t=(log(V2/V1))/(K*sintheta);
		if(t<=0)return 1e9;
		return t;
	};
	double kachalka(double V, double h, double time){
			return LA.Velvety_pull(V,h)*LA.fuel_consumption(V,h)/3600*time;
		};
	void est_obhod(){
		for(int j=kolvo-1;j>=0;j--)
			for(int i=0;i<kolvo;i++){
				double t_r=1e9, t_p=1e9, t_rp=1e9, m_r=1e9, m_p=1e9, m_rp=1e9, Vs=0.0;
				double V=(start_velocity+j*shag_velocity), hs=0.0;
				double h=(start_altitude+(kolvo-1-i)*shag_altitude);
				int n=0;
				if(j!=(kolvo-1)){
					Vs = V + shag_velocity / 2.0;
					double angle_time = angle_razgon_ili_podiem(Vs,h,mass_mintime[i][j+1]);
					double angle_mass = angle_razgon_ili_podiem(Vs,h,minrashod[i][j+1]);
					t_r = time_razgon(Vs,shag_velocity,h,angle_time,mass_mintime[i][j+1]);
					double time = time_razgon(Vs,shag_velocity,h,angle_mass,minrashod[i][j+1]);
					if(time<1e8)m_r = kachalka(Vs,h,time)+minrashod[i][j+1];
					n++;
				};
				if(i!=0){
					hs = h + shag_altitude / 2.0;
					double angle_time = angle_razgon_ili_podiem(V,hs,mass_mintime[i-1][j]);
					double angle_mass = angle_razgon_ili_podiem(V,hs,minrashod[i-1][j]);
					t_p = time_podiem(V,hs,shag_altitude,angle_time,mass_mintime[i-1][j]);
					double time = time_podiem(V,hs,shag_altitude,angle_mass,minrashod[i-1][j]);
					if(time<1e8)m_p = kachalka(V,hs,time)+minrashod[i-1][j];
					n++;
				};
				if(n==2){
					t_rp = time_razgon_podiem(V, V+shag_velocity, hs, shag_altitude,mass_mintime[i-1][j+1]);
					double time = time_razgon_podiem(V, V+shag_velocity, hs, shag_altitude,minrashod[i-1][j+1]);
					if(time<1e8)m_rp = kachalka(Vs,hs,time)+minrashod[i-1][j+1];
				}
				else if(n==0)continue;
				double r_m=(t_r<1e8)?kachalka(Vs, h, t_r):1e9;
				double p_m=(t_p<1e8)?kachalka(V, hs, t_p):1e9;
				double rp_m=(t_rp<1e8)?kachalka(Vs, hs, t_rp):1e9;
				if(j!=(kolvo-1))t_r+=mintime[i][j+1];
				if(i!=0)t_p+=mintime[i-1][j];
				if(n==2)t_rp+=mintime[i-1][j+1];
				double best_t = t_r;
				int best_dir = 1; // 1 - разгон
				double mm = 1e9;
				if (j!=(kolvo-1)&&t_r<1e8) mm=r_m+mass_mintime[i][j+1];
				if (t_p < best_t) {
				    best_t = t_p;
				    best_dir = 2; // 2 - подъем
				    mm = p_m+mass_mintime[i-1][j];
				};
				if (t_rp < best_t) {
				    best_t = t_rp;
				    best_dir = 3; // 3 - подъём-разгон
				    mm = rp_m+mass_mintime[i-1][j+1];
				};
				if (best_t >= 1e8) {
				    mintime[i][j] = 1e9;
				    mass_mintime[i][j] = 0.0;
				} else {
				    mintime[i][j] = best_t;
				    mass_mintime[i][j] = mm;
				};
				direction_mintime[i][j] = best_dir;
				double best_m = m_r;
				int best_dir_m = 1; // 1 - разгон
				if (m_p < best_m) {
				    best_m = m_p;
				    best_dir_m = 2; // 2 - подъем
				};
				if (m_rp < best_m) {
				    best_m = m_rp;
				    best_dir_m = 3; // 3 - подъём-разгон
				};

				if (best_m >= 1e8) minrashod[i][j] = 1e9;
				else minrashod[i][j] = best_m;
				direction_minrashod[i][j] = best_dir_m;
			};

	};
	void pokaji_che_poluchilos(){
		printf("%lf s \n%lf kg\n",mintime[kolvo-1][0],minrashod[kolvo-1][0]);
	};
	void postroit_grafiki() {
	    ofstream f("tu154_dp.plt");
	    if (!f) return;

	    // 1. Траектория МИНИМАЛЬНОГО ВРЕМЕНИ (колонки: 1-время, 2-скорость км/ч, 3-высота м)
	    f << "$min_time << EOD\n";
	    int i = kolvo-1, j = 0;
	    double t_start = mintime[kolvo-1][0];
	    while (true) {
	        double h = start_altitude + (kolvo - 1 - i) * shag_altitude;
	        double V_kmh = (start_velocity + j * shag_velocity) * 3.6;
	        double t_elapsed = t_start - mintime[i][j];
	        f << t_elapsed << " " << V_kmh << " " << h << "\n";

	        if (i == 0 && j == (kolvo-1)) break;
	        int dir = (int)direction_mintime[i][j];
	        if (dir == 1) j++;
	        else if (dir == 2) i--;
	        else if (dir == 3) { i--; j++; }
	        else break;
	    }
	    f << "EOD\n";

	    // 2. Траектория МИНИМАЛЬНОГО РАСХОДА ТОПЛИВА (колонки: 1-топливо кг, 2-скорость км/ч, 3-высота м)
	    f << "$min_fuel << EOD\n";
	    i = kolvo-1; j = 0;
	    double m_start = minrashod[kolvo-1][0];
	    while (true) {
	        double h = start_altitude + (kolvo - 1 - i) * shag_altitude;
	        double V_kmh = (start_velocity + j * shag_velocity) * 3.6;
	        double m_burned = m_start - minrashod[i][j];
	        f << m_burned << " " << V_kmh << " " << h << "\n";

	        if (i == 0 && j == (kolvo-1)) break;
	        int dir = (int)direction_minrashod[i][j];
	        if (dir == 1) j++;
	        else if (dir == 2) i--;
	        else if (dir == 3) { i--; j++; }
	        else break;
	    }
	    f << "EOD\n";

	    // 3. Настройка окон Gnuplot
	    f << "set terminal wxt size 1200,800 font 'Arial,10'\n";
	    f << "set multiplot layout 2,2 title 'Оптимальные траектории ТУ-154 (Вариант 11)'\n";

	    f << "set title 'Сравнение траекторий H(V)'\n";
	    f << "set xlabel 'V, км/ч'; set ylabel 'H, м'; set grid\n";
	    f << "plot $min_time using 2:3 with lines lw 2 lc 'red' title 'Мин. время', "
	         "$min_fuel using 2:3 with lines lw 2 lc 'blue' title 'Мин. топливо'\n";

	    f << "set title 'Высота от времени (Мин. время)'\n";
	    f << "set xlabel 't, c'; set ylabel 'H, м'; set xtics 200; set grid\n";
	    f << "plot $min_time using 1:3 with lines lw 2 lc 'dark-green' title 'H(t)'\n";

	    f << "set title 'Скорость от времени (Мин. время)'\n";
	    f << "set xlabel 't, c'; set ylabel 'V, км/ч'; set xtics 200; set grid\n";
	    f << "plot $min_time using 1:2 with lines lw 2 lc 'orange' title 'V(t)'\n";

	    f << "set title 'Расход топлива по высоте (Мин. топливо)'\n";
	    f << "set xlabel 'G_T, кг'; set ylabel 'H, м'; set xtics autofreq; set grid\n";
	    f << "plot $min_fuel using 1:3 with lines lw 2 lc 'purple' title 'H(G_T)'\n";

	    f << "unset multiplot\n";
	    f.close();

	    system("gnuplot -persistent tu154_dp.plt");
	}

};


int main() {
	setvbuf(stdout, NULL, _IONBF, 0);
	setvbuf(stderr, NULL, _IONBF, 0);
	Pravilnie_dvizhzhenia* POEXALI = new Pravilnie_dvizhzhenia();
	printf("1\n");
	POEXALI->est_obhod();
	printf("2\n");
	POEXALI->pokaji_che_poluchilos();
	printf("3\n");
	POEXALI->postroit_grafiki();
	delete POEXALI;
	return 0;
}
