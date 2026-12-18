#include "misc.h"

namespace {
std::atomic<int> gpu_temp[MAX_NUM_GPUS];
struct InitializeTemperatures {
    InitializeTemperatures() {
        for (auto& temperature : gpu_temp) temperature.store(-1);
    }
} initialize_temperatures;
}

int get_temperature(unsigned int device)
{
    return device < MAX_NUM_GPUS ? gpu_temp[device].load() : -1;
}

void update_temperature(void)
{
#if (ENABLE_NVML==1)
    unsigned int deviceCount;
    NVML_CHECK(nvmlDeviceGetCount( &deviceCount ));

    unsigned int monitoredCount = (deviceCount > MAX_NUM_GPUS) ? MAX_NUM_GPUS : deviceCount;
    if (deviceCount > MAX_NUM_GPUS) {
        fprintf(stderr, "WARNING: Found %u GPUs, but MAX_NUM_GPUS is %u. Clamping to maximum supported.\n", deviceCount, MAX_NUM_GPUS);
    }

    for( unsigned int devIdx = 0; devIdx < monitoredCount; ++devIdx )
    {
        nvmlDevice_t devHandle;
        NVML_CHECK(nvmlDeviceGetHandleByIndex( devIdx, &devHandle ));

        unsigned int devTemperature;
#if (NVML_API_VERSION >= 13)
        nvmlTemperature_t temperature = {nvmlTemperature_v1, NVML_TEMPERATURE_GPU};
        NVML_CHECK(nvmlDeviceGetTemperatureV( devHandle, &temperature ));
        devTemperature = temperature.temperature;
#else
        NVML_CHECK(nvmlDeviceGetTemperature( devHandle, NVML_TEMPERATURE_GPU, &devTemperature ));
#endif
        gpu_temp[devIdx].store(static_cast<int>(devTemperature));

        DEBUG_PRINTF("temperature updated: (gpu %d) %d \n", devIdx, devTemperature);
    }
#endif
}


void get_serial_number(unsigned int devIdx, char* serial)
{
#if (ENABLE_NVML==1)
    try
    {
        nvmlDevice_t devHandle;
        NVML_CHECK(nvmlDeviceGetHandleByIndex( devIdx, &devHandle ));

        unsigned int serialLength = NVML_DEVICE_SERIAL_BUFFER_SIZE;
        NVML_CHECK(nvmlDeviceGetSerial( devHandle, serial, serialLength ));
    }
    catch(const std::runtime_error& e)
    {
        std::strncpy(
            serial,
            "unknown (NVML runtime error)",
            NVML_DEVICE_SERIAL_BUFFER_SIZE);
        serial[NVML_DEVICE_SERIAL_BUFFER_SIZE-1] = '\0';
    }
#else
    (void)(devIdx);
    (void)(serial);
#endif
}


void
get_driver_info(char* info, unsigned int len)
{

    FILE* file = fopen(NV_DRIVER_VER_FILE, "r");
    if (file == NULL){
	PRINTF("Warning: Opening %s failed\n", NV_DRIVER_VER_FILE);
	info[0] = 0;
	return;
    }

    if ( fgets(info, len, file) == NULL){
	PRINTF("Warning: reading file failed\n");
	info[0] = 0;
	fclose(file);
	return;
    }
    fclose(file);

    PRINTF("%s", info);

    return;
}
