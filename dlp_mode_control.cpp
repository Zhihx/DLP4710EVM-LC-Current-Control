/*
	Make sure to do an x86 (Win32) Debug build
	Also be sure to include dlpc347x_internal_patterns.c and .h in the project: will build without,
	but will give lots of strange problems (need to be Administrator to execute, or to clear environment
	PATH variable??!))
*/
#include <chrono>
#include <thread>


#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
using namespace std;

#include <stdlib.h>
#include <windows.h>
#include "dlpc_common.h"
#include "dlpc34xx.h"
#include "cypress_i2c.h"

#include "currents.h"

const string help_string =
R"(
Usage: dlp_mode_control opmode(0 or 1) UpdateFreq(s)
)";

#define SUCCESS                           0
#define FAIL                              1
#define FLASH_WRITE_BLOCK_SIZE            1024
#define FLASH_READ_BLOCK_SIZE             256
#define MAX_WRITE_CMD_PAYLOAD             (FLASH_WRITE_BLOCK_SIZE + 8)
#define MAX_READ_CMD_PAYLOAD              (FLASH_READ_BLOCK_SIZE  + 8)

static uint8_t s_WriteBuffer[MAX_WRITE_CMD_PAYLOAD];
static uint8_t s_ReadBuffer[MAX_READ_CMD_PAYLOAD];

uint32_t WriteI2C(uint16_t WriteDataLength, uint8_t* WriteData,	DLPC_COMMON_CommandProtocolData_s* ProtocolData)
{
	if(!CYPRESS_I2C_WriteI2C(WriteDataLength, WriteData)) return FAIL;
	return SUCCESS;
}

uint32_t ReadI2C(uint16_t WriteDataLength, uint8_t* WriteData, uint16_t ReadDataLength,
	uint8_t* ReadData, DLPC_COMMON_CommandProtocolData_s* ProtocolData)
{
	if(!CYPRESS_I2C_WriteI2C(WriteDataLength, WriteData)) return FAIL;
	if(!CYPRESS_I2C_ReadI2C(ReadDataLength, ReadData)) return FAIL;
	return SUCCESS;
}

// end of stuff from dlpc347x_samples.c

int get_pos_int(const string &s)
{
	int n = 0;
	for(auto &c: s) {
		if(c >= '0' && c <= '9')
			n = 10 * n + (c - '0');
		else
			throw "bad integer: " + s;
	}
	return n;
}

int main(int argc, char** argv)
{
	DLPC34XX_PatternConfiguration_s config;
	DLPC34XX_OperatingMode_e opmode = DLPC34XX_OM_EXTERNAL_VIDEO_PORT;
	bool send_pattern_config = false;

	uint16_t UpdateFreq = 0;

	uint16_t RedLedCurrent = 0;
	uint16_t GreenLedCurrent = 0;
	uint16_t BlueLedCurrent = 0;


	// reason for nulling out the PATH variable: I've found, for some reason, that if the PATH variable is long enough,
	// the communications calls in this program don't work
	// SetEnvironmentVariable(L"PATH", L"");

	try {
		vector<string> args;
		if(argc < 1)
			throw "Command-line problem";
		else if(argc == 1) {
			cout << "enter arguments: ";
			string line;
			getline(cin, line);
			istringstream str(line);
			string arg;
			while(str >> arg) args.push_back(arg);
		}
		else {
			for(int i = 1; i < argc; i++) args.push_back(argv[i]);
		}
		const int n_args = args.size();

		if(n_args == 1 && (args[0] == "?" || args[0] == "help" || args[0] == "h" || args[0] == "-h" || args[0] == "--help"))
			throw help_string;

		send_pattern_config = true;
		if (get_pos_int(args[0]) == 0) {
			opmode = DLPC34XX_OM_EXTERNAL_VIDEO_PORT;			// External Video Port
		}
		else if (get_pos_int(args[0]) == 1) {
			opmode = DLPC34XX_OM_SENS_EXTERNAL_PATTERN;			// External Pattern Streaming
		}
		config.RedIlluminator = DLPC34XX_IE_ENABLE;				// Red enabled
		config.GreenIlluminator = DLPC34XX_IE_ENABLE;			// Green enabled
		config.BlueIlluminator = DLPC34XX_IE_ENABLE;			// Blue enabled
		
		config.NumberOfPatterns = 1;							// PatternsPerFrame 1
		config.SequenceType = DLPC34XX_ST_EIGHT_BIT_RGB;		// 8 bit
		config.PreIlluminationDarkTime = 500;
		config.IlluminationTime = 15000;
		config.PostIlluminationDarkTime = 300;

		UpdateFreq = get_pos_int(args[1]);						// UpdateFreq, time to update
	}
	catch(const char *s) {
		cout << s << endl;
		exit(1);
	}
	catch(const string &s) {
		cout << s << endl;
		exit(1);
	}

	DLPC_COMMON_InitCommandLibrary(s_WriteBuffer, sizeof(s_WriteBuffer), s_ReadBuffer, sizeof(s_ReadBuffer), WriteI2C, ReadI2C);
	CYPRESS_I2C_ConnectToCyI2C();
	CYPRESS_I2C_RequestI2CBusAccess();
	DLPC34XX_WriteLookSelect(0);
	try {
		if(send_pattern_config) {
			const uint32_t ret = DLPC34XX_WritePatternConfiguration(&config);
			if(ret != 0) throw "error in attempting to write pattern configuration";
		}
		const uint32_t ret = DLPC34XX_WriteOperatingModeSelect(opmode);
		if(ret != 0) throw "error in attempting to write operating mode";

		// Load currents from .txt file
		std::vector<int> Currents = load_signal_from_file();
		std::cout << "Number of currents loaded " << Currents.size() << std::endl;

		for (int i = 0; i < Currents.size(); i++) {

			uint16_t CurrentTemp = Currents[i];
			RedLedCurrent = CurrentTemp;
			GreenLedCurrent = CurrentTemp;
			BlueLedCurrent = CurrentTemp;
			const uint32_t ret_led_current = DLPC34XX_WriteRgbLedCurrent(RedLedCurrent, GreenLedCurrent, BlueLedCurrent);
			if (ret_led_current != 0) throw "error in attempting to write LED current";

			uint16_t r = 0;
			uint16_t g = 0;
			uint16_t b = 0;
			const uint32_t isReadCurrSuccess = DLPC34XX_ReadRgbLedCurrent(&r, &g, &b);
			std::cout << "Target current: " << CurrentTemp << "mA" << std::endl;
			std::cout << "Current: "<< "("<< i << ") " << r << " " << g << " " << b << "mA" << std::endl;
			Sleep(UpdateFreq*1000);
			
		}
	}
	catch(const char *s) {
		cout << s << endl;
	}
	catch(const string &s) {
		cout << s << endl;
	}

	CYPRESS_I2C_RelinquishI2CBusAccess();
}
