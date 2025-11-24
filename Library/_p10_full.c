#include "_p10_full.h"

extern uint8_t flag_croll;
extern uint8_t buffer_display[COLOR_RGB][NUMBER_OF_ROW][NUMBER_OF_PANEL];
extern uint8_t buffer_display2[COLOR_RGB][NUMBER_OF_ROW][NUMBER_OF_PANEL];
/** @brief: send data through 74HC595, and use three 74HC595 for one port, since you use RGB led*/
void send_data(uint8_t byte_r1, uint8_t byte_g1, uint8_t byte_b1, uint8_t byte_r2, uint8_t byte_g2, uint8_t byte_b2){
	for(uint8_t bit = 0 ; bit < BIT_74HC595 ; bit++){
		RED1(byte_r1, bit);
		GREEN1(byte_g1, bit);
		BLUE1(byte_b1, bit);
		
		RED2(byte_r2, bit);
		GREEN2(byte_g2, bit);
		BLUE2(byte_b2, bit);
		
		SCK(0); SCK(1); //clock shift bit in 74HC595
	}
}




/** @brief: write number of row for 74HC138*/
void enbale_row(uint8_t row){
	switch(row){
//		case 0: A(0); B(0); C(0); break;
//		case 1: A(0); B(0); C(1); break; //r5
//		case 2: A(0); B(1); C(0); break; //3
//		case 3: A(0); B(1); C(1); break; //7
//		case 4: A(1); B(0); C(0); break; //2
//		case 5: A(1); B(0); C(1); break; //6
//		case 6: A(1); B(1); C(0); break; //4
//		case 7: A(1); B(1); C(1); break; //8
		
		
		case 0: A(0); B(0); C(0); break;
		case 1: A(1); B(0); C(0); break; //2
	  case 2: A(0); B(1); C(0); break; //3
		case 3: A(1); B(1); C(0); break; //4
		case 4: A(0); B(0); C(1);	break; //r5
		case 5: A(1); B(0); C(1); break; //6
		case 6: A(0); B(1); C(1); break; //7
		case 7: A(1); B(1); C(1); break; //8
	}
	OE(0); //enable panels led P10
}




void _led_matrix_setpx(int8_t x, int8_t y , uint8_t color){
	
	if((x > size_x - 1) || (y > size_y  - 1) || x < 0 || y < 0) return; //if out graphic led
	
	if((color & R_MASK) != 0) buffer_display2[INDICATE_RED][y][x/8] |= (0x80 >> (x%8)); //set color red
	else buffer_display2[INDICATE_RED][y][x/8] &= ~(0x80 >> (x%8));	//clear color red
	
	if((color & G_MASK) != 0) buffer_display2[INDICATE_GREEN][y][x/8] |= (0x80 >> (x%8)); //set color green
	else buffer_display2[INDICATE_GREEN][y][x/8] &= ~(0x80 >> (x%8)); //clear color green
	
	if((color & B_MASK) != 0) buffer_display2[INDICATE_BLUE][y][x/8] |= (0x80 >> (x%8)); //set color blue
	else buffer_display2[INDICATE_BLUE][y][x/8] &= ~(0x80 >> (x%8)); // clear color blue
	
}

void _led_matrix_wchar(char charr, uint8_t color){
	for(int8_t y = y_pos ; y < 7 +  y_pos ; y++){
		for(int8_t x = x_pos ; x < 6 + x_pos ; x++){
			if((led_font8x8[charr - 32][y-y_pos] & (0x80 >> (x - x_pos))) != 0)
				_led_matrix_setpx(x, y, color);
			else
				_led_matrix_setpx(x, y, 0x00);
		}
	}
	x_pos += 6;
}

void _led_matrix_wchar_small(char charr, uint8_t color){
	for(int8_t y = y_pos ; y < 8 +  y_pos ; y++){
		for(int8_t x = x_pos ; x < 5 + x_pos ; x++){
			if((led_font5x8[charr - 48][y-y_pos] & (0x80 >> (x - x_pos))) != 0)
				_led_matrix_setpx(x, y, color);
			else
				_led_matrix_setpx(x, y, 0x00);
		}
	}
	x_pos += 6;
}

void _led_matrix_update(){
	for(uint8_t count_row = 0 ; count_row < 8 ; count_row++){
		for(uint8_t count_panel = 0 ; count_panel < NUMBER_OF_PANEL ; count_panel++){
			buffer_display[INDICATE_RED][count_row][count_panel] =buffer_display2[INDICATE_RED][count_row][count_panel];
			buffer_display[INDICATE_GREEN][count_row][count_panel] = buffer_display2[INDICATE_GREEN][count_row][count_panel];
			buffer_display[INDICATE_BLUE][count_row][count_panel] = 	buffer_display2[INDICATE_BLUE][count_row][count_panel];
		
			buffer_display[INDICATE_RED][count_row+8][count_panel] = 	buffer_display2[INDICATE_RED][count_row+8][count_panel];
			buffer_display[INDICATE_GREEN][count_row+8][count_panel] =  buffer_display2[INDICATE_GREEN][count_row+8][count_panel];
			buffer_display[INDICATE_BLUE][count_row+8][count_panel] = buffer_display2[INDICATE_BLUE][count_row+8][count_panel];
		}
	}
}

void _led_matrix_wstring(char *str, uint8_t color){
	while(*str){
		_led_matrix_wchar(*str, color);
		++str;
	}
}

void _led_matrix_wstring_small(char *str, uint8_t color){
	while(*str){
		_led_matrix_wchar_small(*str, color);
		++str;
	}
}

void _led_matrix_clear(uint8_t x1, uint8_t x2, uint8_t y1, uint8_t y2){
	for(uint8_t x = x1 ; x < x2 ; x++){
		for(uint8_t y = y1 ; y < y2 ; y++){
			_led_matrix_setpx(x,y,0);
		}
	}
}

void _led_matrix_xy(int8_t x, int8_t y){
	x_pos = x;
	y_pos = y;
}
void _led_matrix_init(int8_t x, int8_t y){
	size_x = x;
	size_y = y;
}

void scroll_down(void){
	for(uint8_t count_row = 0 ; count_row < 8 ; count_row++){
		for(uint8_t count_panel = 0 ; count_panel < NUMBER_OF_PANEL ; count_panel++){
			buffer_display[INDICATE_RED][count_row][count_panel]   =    buffer_display2[INDICATE_RED][count_row][count_panel];
			buffer_display[INDICATE_GREEN][count_row][count_panel] =    buffer_display2[INDICATE_GREEN][count_row][count_panel];
			buffer_display[INDICATE_BLUE][count_row][count_panel]  = 	  buffer_display2[INDICATE_BLUE][count_row][count_panel];
			
			buffer_display2[INDICATE_RED][count_row+8][count_panel]   = 0x00;
		  buffer_display2[INDICATE_GREEN][count_row+8][count_panel] = 0x00;
			buffer_display2[INDICATE_BLUE][count_row+8][count_panel]  = 0x00;
		}
	}
}
void scroll_right_left(void){
	for(uint8_t count_row = 0 ; count_row < 8 ; count_row++){
		for(uint8_t count_panel = 0 ; count_panel < NUMBER_OF_PANEL ; count_panel++){
			buffer_display[INDICATE_RED][count_row+8][count_panel]   =    buffer_display2[INDICATE_RED][count_row+8][count_panel];
			buffer_display[INDICATE_GREEN][count_row+8][count_panel] =    buffer_display2[INDICATE_GREEN][count_row+8][count_panel];
			buffer_display[INDICATE_BLUE][count_row+8][count_panel]  = 	  buffer_display2[INDICATE_BLUE][count_row+8][count_panel];
			
			buffer_display2[INDICATE_RED][count_row][count_panel]   = 0x00;
		  buffer_display2[INDICATE_GREEN][count_row][count_panel] = 0x00;
			buffer_display2[INDICATE_BLUE][count_row][count_panel]  = 0x00;
		}
	}
}
