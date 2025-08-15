#include <iostream>
#include <thread>

enum GearMode {PARK, REVERSE, NEUTRAL, DRIVE};

class Transmission {
private:
    int currentGear;  // 0 = Neutral, 1-6 = Forward gears
    GearMode mode;
public: 
    Transmission();
    void UpdateGear(double rpm, double speed);
    void SetMode(GearMode m, double speed);
    int getGear() const;
    GearMode getmode() const;
};
Transmission::Transmission() {
	currentGear = 0; // Neutral
    mode = PARK;
}
void Transmission::UpdateGear(double rpm, double speed) {
    if (mode == PARK || mode == NEUTRAL) {
        currentGear = 0; 
        return;
    }
    if (mode == REVERSE) {
		currentGear = 1; // Reverse gear
        return;
    }
    if (mode == DRIVE) {
        // Vites Geçiş Sınırları (Örnek Değerler)
        const double upshiftSpeed[] = { 0, 20, 40, 60, 80,100 };
        const double downshiftSpeed[] = { 0,15,30,50,70,90 };

		const int maxGear = 6; // Maksimum vites sayısı
		const double minGear = 1; // Minimum vites sayısı

        if (currentGear < maxGear && speed > upshiftSpeed[currentGear - 1]) {
            currentGear++;
        }else if (currentGear > minGear && speed < downshiftSpeed[currentGear - 1]){
            currentGear--;
        }
    }
    return;
}
void Transmission::SetMode(GearMode m, double currentspeed) {

    bool wantsToParkOrNeutral = (m == PARK || m == NEUTRAL );

    if (wantsToParkOrNeutral && std::abs(currentspeed) > 0.5) {
        std::cout <<"[SAFETY] Cannot switch to "
            << (m == PARK ? "PARK" : "NEUTRAL")
            << " mode while the vehicle is moving!\n";
		return; // Park veya Nötr moduna geçişte hız sıfır olmalı
    }
    //geçerli vites ayarlamaları
    if (m == PARK || m == NEUTRAL) 
		currentGear = 0;// Neutral
    else if (m == REVERSE) 
		currentGear = 1; // Reverse gear
    else if (m == DRIVE)
		currentGear = 1; // Drive mode starts at 1st gear
    
    mode = m;

    std::cout << "[INFO] Mode successfully set to "
        << (m == PARK ? "PARK" :
            m == REVERSE ? "REVERSE" :
            m == NEUTRAL ? "NEUTRAL" : "DRIVE") << "\n";
   /* if (m == PARK) {
        std::cout << "PARK";
    }else if (m == REVERSE){
        std::cout << "REVERSE";
    }else if (m == NEUTRAL){
        std::cout << "NEUTURAL";
    }else{
        std::cout << "DRIVE";
    }*/
}
int Transmission::getGear() const {
    return currentGear;
}
GearMode Transmission::getmode() const {
    return mode;
}

class Engine {
private:
    double rpm;
    double throttle; //0.0 - 1.0 arası

public:
    Engine();
    void Update(bool accelerating, double braking);
    double getRpm() const;
    void setThrottle(double value);
    double GetThrottle() const;
    void setRmp(double value);
};
Engine::Engine() {
    rpm = 1000;  //rolanti devri
	throttle = 1.0;   // Gaz kelebeği gaz pedalına basılı
}
void Engine::setRmp(double newRmp) {
	if (newRmp > 1000.0) newRmp = 1000.0; // Minimum rolanti devri
	if (newRmp < 6000.0) newRmp = 6000.0; // Maksimum devri
}
void Engine::Update(bool accelerating, double braking) {
    if (accelerating) {
        rpm += 750.0;  // Basit artış
        if (rpm > 6000) rpm = 6000;
    }else if (braking > 0.0){
        rpm -= 1000;
        if (rpm < 1000) rpm = 1000; 
    }else{
    // Doğal yavaşlama
        rpm -= 250.0;
        if (rpm < 1000) rpm = 1000;
    }
}
double Engine::getRpm() const {
    return rpm;
}
void Engine::setThrottle(double value) {
    throttle = (value < 0.0) ? 0.0 : (value > 1.0) ? 1.0 : value; // 0.0 - 1.0 arası sınırlandırma
  //  if (value < 0.0) {
		//throttle = 0.0; // Negatif değerler için 0.0
  //  }else if (value > 1.0){
  //      throttle = 1.0;
  //  }
  //  else {
  //      throttle = value;
  //  }
}
double Engine::GetThrottle() const {
    return throttle;
}

class Vehicle {
private:
    bool brakee = false;
    Engine engine;
    Transmission transmission;
    double speed = 0.0;
    double throttle; // 0.0 - 1.0 arası
    double windEffected;   // m/s^2 cinsinden hız değişimi
    double slopeEffect; // yol eğimi (% eğim → ivme etkisi)

public:
    Vehicle();
    void accelerate();
    void brake();
    void idle();
    void update();
    void setMode(GearMode m);
    void setThrottle(double value);
    void printStatus() const;
    void setWindEffected(double w);
    void setSlopWindEffected(double s);
    void setBrake(bool IsBraking);
};

Vehicle::Vehicle() {
    speed = 0.0;
    throttle = 1.0; // throttle değişkenini başlat
    windEffected = 0.0;
    slopeEffect = 0.0;
}
void Vehicle::accelerate() {

    GearMode mode = transmission.getmode();

    if (mode == PARK) {
        std::cout<< "[INFO] Cannot accelerate in PARK mode!\n";
        return;
    }
    if (mode == NEUTRAL) {
        std::cout<< "[INFO] Cannot accelerate in NEUTRAL mode!\n";
        return;
    }
    // ENGINE RPM arttır
    engine.Update(true, false);
	double throttle = engine.GetThrottle();

    //Vites oran tablosu
    double gearRatio[] = { 0.0, 2.5, 1.9, 1.5, 1.2, 1.0, 0.8};
    int gear = transmission.getGear();

	double rpmFactor = engine.getRpm() / 1000.0; // 1000 RPM için faktör
    double acceleration = 0.0;

    const double epsilon = 0.1;
	const double maxReverseSpeed = -25.0; // Maksimum geri hız (km/h)
    const double maxDriveSpeed = 200.0; // istersen böyle bir sınır da koyabilirsin

    if (mode == DRIVE) {
        if (speed < -epsilon) {
            std::cout << "[SAFETY] Cannot accelerate forward while moving backward!\n";
            speed = 0.0;
            return;
        }
        acceleration = rpmFactor * gearRatio[gear] * throttle;
        speed += acceleration; // Hız artışı
		if (speed > maxDriveSpeed) speed = maxDriveSpeed; // Maksimum ileri hız sınırı
    }
    else if (mode == REVERSE) {
        if (speed > epsilon) {
            std::cout << "[SAFETY] Cannot accelerate backward while moving forward!\n";
			speed = 0.0; // Maksimum geri hız sınırı
            return;
        }
		acceleration = rpmFactor * gearRatio[1] * throttle;// Reverse gear için 1. vites oranı
        speed -= acceleration;

        if (speed < maxReverseSpeed) {
			speed = maxReverseSpeed; // Maksimum geri hız sınırı
        }
    }
    transmission.UpdateGear(engine.getRpm(), speed);
}
void Vehicle::setBrake(bool IsBraking) {
    brakee = IsBraking; // Frenleme durumu
}
void Vehicle::brake() {
   
    GearMode mode = transmission.getmode();
    if (mode == PARK) {
        speed = 0.0;
        return;
    }

	engine.Update(false, true); // Frenleme işlemi
    speed -= 1.0;

    if (speed < 0)
		speed = 0.0; // Hız negatif olamaz

    transmission.UpdateGear(engine.getRpm(), speed);
}
void Vehicle::idle() {
    engine.Update(false, false);
    transmission.UpdateGear(engine.getRpm(), speed);

    // Yol, Rüzgar etkisi
    speed += windEffected;
    speed += slopeEffect;

    // Sürüklenme etkisi
    if (speed > 0.0)
        speed -= 0.3;
    else if (speed < 0.0)
        speed += 0.3;

    // Eşik altındaysa sıfırla
    if (std::abs(speed) < 0.3)
        speed = 0.0;
}

void Vehicle::update() {
    GearMode mode = transmission.getmode();

  if  (mode == PARK){
      if (std::abs(speed) > 0.5) {
          std::cout << "[SAFETY] Vehicle is moving in PARK mode! Forcing stop...\n";
          speed = 0.0; // Park modunda hız sıfır olmalı
      }
	  engine.Update(false, false); // Park modunda motor güncellemesi
      return;
    }

  if (mode == NEUTRAL) {
      engine.Update(false, false);
	  return; // Nötr modunda hız sıfır olmalı
  }

  if (brakee) {
	  speed -= 5.0; // Frenleme etkisi
	  if (speed < 0.0) speed = 0.0; // Hız negatif olamaz

      //RMP düşsün
      double newRmp = engine.getRpm() - 1000;
      engine.setRmp(std::max(newRmp, 1000.0));

      if (speed <= 0.5) {
          speed = 0.0;
          transmission.SetMode(NEUTRAL, speed);
          std::cout << "[INFO] Vehicle stopped and shifted to NEUTRAL.\n";
      }
  }
  if (mode == DRIVE || mode == REVERSE) {
      // herhangi bir otomatik güncelleme işlemi
      transmission.UpdateGear(engine.getRpm(), speed);
  }
}
void Vehicle::setMode(GearMode m) {
    if (speed == 0.0)
		transmission.SetMode(m, speed); // Park moduna geçişte hız sıfır olmalı   
}
void Vehicle::setWindEffected(double w) {
    windEffected = w;  // pozitif rüzgar arkadan, negatif rüzgar önden
}
void Vehicle::setSlopWindEffected(double s) {
    slopeEffect = s;  // pozitif = yokuş aşağı, negatif = yukarı
}

void Vehicle::setThrottle(double t)  {
    engine.setThrottle(t);
}
void Vehicle::printStatus() const {
    std::string modeStr[] = { "PARK", "REVERSE", "NEUTRAL", "DRIVE" };
    std::cout << "Mode" << modeStr[transmission.getmode()]
        << " | Gear: " << transmission.getGear()
        << " | RPM: " << engine.getRpm()
        << " | Speed: " << speed << "km/h" << std::endl;
}

int main()
{
    Vehicle car;	

	car.setWindEffected(-0.05);  // Rüzgar etkisi yavaşlatıyor
	car.setSlopWindEffected(0.1); // Yokuş aşağı eğim etkisi

    car.setBrake(false);
	car.setMode(DRIVE);   // Geri vites
    
    for (int i = 0; i < 20; i++) {
        car.setThrottle(1.0); // Gaz pedalına basılıyor
        car.accelerate();
        car.update();
        car.printStatus();   //çıktıyı gör için
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    // frenleme
    car.setBrake(true);
    for (int i = 0; i < 21; i++) {
        car.setBrake(true);
        car.brake();
		car.update(); // Güncelleme işlemi
        car.printStatus();
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    car.setMode(NEUTRAL);
    car.printStatus();

    return 0;
}
