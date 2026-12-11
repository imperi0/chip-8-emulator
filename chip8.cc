#ifndef _CHIP_8
#define _CHIP_8

#include <fstream>
#include <cstdlib>
#include <ctime>
// Addresses
const unsigned int START_ADDRESS=0x200;
const unsigned int FONT_START_ADDRESS=0x50; 	// 0x50–0x9F

// Sizes
const unsigned int FONT_VALUES_SIZE=16*5; 	// 5 byte values for each font (0-F)


uint8_t FONT_VALUES[FONT_VALUES_SIZE]={		
	0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
	0x20, 0x60, 0x20, 0x20, 0x70, // 1
	0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
	0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
	0x90, 0x90, 0xF0, 0x10, 0x10, // 4
	0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
	0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
	0xF0, 0x10, 0x20, 0x40, 0x40, // 7
	0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
	0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
	0xF0, 0x90, 0xF0, 0x90, 0x90, // A
	0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
	0xF0, 0x80, 0x80, 0x80, 0xF0, // C
	0xE0, 0x90, 0x90, 0x90, 0xE0, // D
	0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
	0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

class chip8 {

public:
	// These are the things avail in emulator
	uint8_t registers[16];			// V0-VF
	uint8_t memory[4096];			// RAM (Total memory)
	uint16_t pc;				// Program counter
	uint16_t index;				// 12 bit index
	uint16_t stack[16];			// stack, to store 12 bit adresses (program counter value mostly)
	uint8_t sp;				// stack pointer	
	uint8_t delayTimer;			// 60Hz delay timer
	uint8_t soundTimer;			// same as above
	uint8_t keypad[16];
	bool display[64*32];
	uint16_t opcode;

	chip8();
	
	void loadROM(const char* filename);
	
	void cycle();

	// Opcode functions
	void OP_00E0();
	void OP_00EE();
	void OP_1NNN(uint16_t address);
	void OP_6XNN(uint8_t regNum, uint8_t regData);
	void OP_7XNN(uint8_t regNum, uint8_t regData);
	void OP_ANNN(uint16_t address);
};

chip8::chip8(){ // CPU init
	this->pc=START_ADDRESS;
	this->sp=0;
	this->opcode=0;
	this->index=0;	
	for(int i=0; i<64*32; i++){
		this->display[i]=0;
	}
	for(int i=0; i<FONT_VALUES_SIZE; i++){
		this->memory[FONT_START_ADDRESS+i]=FONT_VALUES[i];
	}
	std::srand(std::time(nullptr));
}

// Used an already written template for this cus idk c++ file handling
void chip8::loadROM(const char* filename)
{
	std::ifstream file(filename, std::ios::binary | std::ios::ate);
	if (file.is_open()){
		std::streampos size = file.tellg();
		char* buffer = new char[size];
		
		file.seekg(0, std::ios::beg);
		file.read(buffer, size);
		file.close();

		for (long i=0; i<size; i++){
			memory[START_ADDRESS+i]=buffer[i];
		}

		delete[] buffer;
	}
}

// Clear screen (clear the video)
void chip8::OP_00E0(){
	for(int i=0; i<64*32; i++){
		display[i]=0;
	}
}

// Return from sub routine
void chip8::OP_OOEE(){
	sp=sp-1;
	pc=stacl[sp];
}

// JUMP
void chip8::OP_1NNN(uint16_t address){
	// also do decoding here
	// uint16_t address=opcode&0x0FFFu;
	pc=address;
}

// Call sub routine (call address)
void chip8::OP_2NNN(uint16_t address){
	stack[sp]=pc;
	sp=sp+1;
	pc=address;
}

// Skip next instruction if Vx==NN
void chip8::OP_3XNN(uint8_t regNum, uint8_t cmpValue){
	if(registers[regNum]==cmpValue){
		pc+=2;
	}
}

// Skip next instruction if Vx!=NN
void chip8::OP_4XNN(uint8_t regNum, uint8_t cmpValue){
	if(registers[regNum]!=cmpValue){
		pc+=2;
	}
}

// Skip next instuction if Vx=Vy
void chip8::OP_5XY0(uint8_t regX, uint8_t regY){
	if(registers[regX]==registers[regY]){
		pc+=2'
	}
}

// SET
void chip8::OP_6XNN(uint8_t regNum, uint8_t regData){
	registers[regNum]=regData;
}

// ADD without flags
void chip8::OP_7XNN(uint8_t regNum, uint8_t regData){
	registers[regNum]=registers[regNum]+regData;
}

// Set Vx=Vy
void chip8::OP_8XY0(uint8_t regX, uint8_t regY){
	registers[regX]=registers[regY];
}

// Set Vx=Vx|Vy
void chip8::OP_8XY1(uint8_t regX, uint8_t regY){
	registers[regX]=registers[regX]|registers[regY];
}

// Set Vx=Vx&Vy
void chip8::OP_8XY2(uint8_t regX, uint8_t regY){
	registers[regX]=registers[regX]&registers[regY];
}

// Set Vx=Vx^Vy
void chip8::OP_8XY3(uint8_t regX, uint8_t regY){
	registers[regX]=registers[regX]^registers[regY];
}

// Set Vx = Vx+Vy, set VF=carry
void chip8::OP_8XY4(uint8_t regX, uint8_t regY){
	uint16_t sum=registers[regX]+registers[regY];
	if(sum>0xFF){
		registers[0xF]=1;
	}else{
		registers[0xF]=0;
	}
	registers[regX]=sum&0xFFu;
}

// Set Vx = Vx-Vy, set VF=NOT borrow.
void chip8::OP_8XY5(uint8_t regX, uint8_t regY){
	if(registers[regX]>registers[regY]){
		registers[0xF]=1;
	}else{
		registers[0xF]=0;
	}
	registers[regX]=registers[regX]-registers[regY];
}

// Dividie Vx by 2 and VF=LSB (Basically LSRS)
void chip8::OP_8XY6(uint8_t regX){
	registers[0xF]=registers[regX]&1u;
	registers[regX]=registers[regX]>>1;
}

// SUBN
void chip8::OP_8XY6(uint8_t regX, uint8_t regY){
	if(registers[regY]>registers[regX]){
		registers[0xF]=1;
	}else{
		registers[0xF]=0;
	}
	registers[regX]=registers[regY]-registers[regX];
}

// LSLS
void chip8::OP_8XY7(uint8_t regX){
	registers[0xF]=(registers[regX]>>0x7u)&0x1;
	registers[regX]=registers[0xF]<<1;
}

// SNE
void chip8::OP_9XY0(uint8_t regX, uint8_t regY){
	if(registers[regX]!=registers[regY]){
		pc+=2;
	}
}

// SET INDEX
void chip8::OP_ANNN(uint16_t address){
	index=address;
}

// Jump to location NNN+V0
void chip8::OP_BNNN(uint16_t address){
	pc=address+registers[0];
}

// Vx=random&NN;
void chip8::OP_CXNN(uint8_t regX, uint8_t number){
	registers[regX]=std::rand()&number;
}

// TODO : After implementing a working version, implement the same using opcode table
void chip8::cycle(){
	opcode=memory[pc]<<0x8u | memory[pc+1];
	pc=pc+2;
	
	// TODO : Decode
	// TODO : Execute
}


#endif


// Copy this somewhere else later

// Example F

//11110000 0xF0
//10000000 0x80
//11110000 0xF0
//10000000 0x80
//10000000 0x80
