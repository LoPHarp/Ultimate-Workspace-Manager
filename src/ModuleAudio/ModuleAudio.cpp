#include "ModuleAudio.hpp"

#include <windows.h>
#include <mmdeviceapi.h>

using namespace std;

interface __declspec(uuid("87CE5498-68D6-44E5-9215-6DA47EF883D8")) IPolicyConfig : public IUnknown
{
public:
	// Читает текущие системные настройки частоты дискретизации (Sample Rate) 
	// и битности (Bit Depth), с которыми работает системный микшер Windows.
	virtual HRESULT GetMixFormat(PCWSTR, WAVEFORMATEX**) = 0;

	// Получает аппаратные возможности конкретного устройства (DAC/ADC), 
	// игнорируя программный микшер. Узнает, что физически может железо.
	virtual HRESULT GetDeviceFormat(PCWSTR, INT, WAVEFORMATEX**) = 0;

	// Сбрасывает формат устройства к заводским настройкам (Default). 
	// Полезно для программного "ребута" зависшей аудиокарты.
	virtual HRESULT ResetDeviceFormat(PCWSTR) = 0;

	// Принудительно устанавливает новый формат аудиоустройства. 
	// Позволяет программно выкрутить качество звука на максимум (например, 192kHz/24bit).
	virtual HRESULT SetDeviceFormat(PCWSTR, WAVEFORMATEX*, WAVEFORMATEX*) = 0;

	// Читает текущий размер аудиобуфера. 
	// Этот параметр напрямую влияет на задержку (Latency) вывода звука.
	virtual HRESULT GetProcessingPeriod(PCWSTR, INT, PINT, PINT) = 0;

	// Изменяет размер аудиобуфера. 
	// Можно уменьшить для киберспорта или увеличить для устранения "треска" звука.
	virtual HRESULT SetProcessingPeriod(PCWSTR, PINT) = 0;

	// Проверяет, работает ли аудиокарта в разделяемом (Shared) 
	// или монопольном (Exclusive) режиме.
	virtual HRESULT GetShareMode(PCWSTR, struct DeviceShareMode*) = 0;

	// Устанавливает режим доступа. 
	// Позволяет программе забрать эксклюзивный контроль над звуком, заглушив все остальное.
	virtual HRESULT SetShareMode(PCWSTR, struct DeviceShareMode*) = 0;

	// Прямое чтение скрытых параметров устройства из реестра и аудио-движка.
	virtual HRESULT GetPropertyValue(PCWSTR, const PROPERTYKEY&, PROPVARIANT*) = 0;

	// Изменяет системные параметры. 
	// Позволяет кодом включать/выключать Spatial Audio, тонкомпенсацию или Bass Boost.
	virtual HRESULT SetPropertyValue(PCWSTR, const PROPERTYKEY&, PROPVARIANT*) = 0;

	// Назначает устройство вывода/ввода по умолчанию для указанной роли 
	// (Console - система/игры, Communications - дискорд/звонки).
	virtual HRESULT SetDefaultEndpoint(PCWSTR, ERole) = 0;

	// Управляет отображением устройства в системе.
	// Передача 0 полностью скроет виртуальный кабель или монитор из настроек звука Windows.
	virtual HRESULT SetEndpointVisibility(PCWSTR, INT) = 0;
};

ModuleAudio& ModuleAudio::GetInstance()
{
	static ModuleAudio instance;
	return instance;
}

void ModuleAudio::ChangeOutput()
{

}