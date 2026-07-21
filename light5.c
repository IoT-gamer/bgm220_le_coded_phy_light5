/****************************************************************************
** Copyright (C) 2026 MikroElektronika d.o.o.
** Contact: https://www.mikroe.com/contact
**
** Permission is hereby granted, free of charge, to any person obtaining a copy
** of this software and associated documentation files (the "Software"), to deal
** in the Software without restriction, including without limitation the rights
** to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
** copies of the Software, and to permit persons to whom the Software is
** furnished to do so, subject to the following conditions:
** The above copyright notice and this permission notice shall be
** included in all copies or substantial portions of the Software.
**
** THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
** EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
** OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
** IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
** DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT
** OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE
**  USE OR OTHER DEALINGS IN THE SOFTWARE.
****************************************************************************/

/*!
 * @file light5.c
 * @brief Light 5 Click Driver.
 */

#include "light5.h"
#include "sl_i2cspm_instances.h" 
#include <stddef.h>

err_t light5_default_cfg ( light5_t *ctx ) 
{
    err_t error_flag = LIGHT5_OK;
    
    if ( LIGHT5_ERROR == light5_check_communication ( ctx ) )
    {
        return LIGHT5_ERROR;
    }
    error_flag |= light5_write_reg ( ctx, LIGHT5_REG_CONFIG_0, LIGHT5_CONFIG_0_QWAKE_DIS | 
                                                               LIGHT5_CONFIG_0_RANGE_AUTO | 
                                                               LIGHT5_CONFIG_0_CONV_50MS | 
                                                               LIGHT5_CONFIG_0_OP_MODE_CONTINUOUS | 
                                                               LIGHT5_CONFIG_0_LATCH_EN | 
                                                               LIGHT5_CONFIG_0_INT_POL_LOW | 
                                                               LIGHT5_CONFIG_0_FAULT_COUNT_1 );
    error_flag |= light5_write_reg ( ctx, LIGHT5_REG_CONFIG_1, LIGHT5_CONFIG_1_RESERVED | 
                                                               LIGHT5_CONFIG_1_THRESHOLD_CH0 | 
                                                               LIGHT5_CONFIG_1_INT_DIR_OUTPUT | 
                                                               LIGHT5_CONFIG_1_INT_CFG_EVERY_4_CONV | 
                                                               LIGHT5_CONFIG_1_I2C_BURST_ENABLE );

    return error_flag;
}

// Silicon Labs Implementation of light5_write_reg
err_t light5_write_reg ( light5_t *ctx, uint8_t reg, uint16_t data_in )
{
    I2C_TransferSeq_TypeDef seq;
    I2C_TransferReturn_TypeDef ret;
    uint8_t data_buf[3];

    data_buf[0] = reg;
    data_buf[1] = (uint8_t)((data_in >> 8) & 0xFF);
    data_buf[2] = (uint8_t)(data_in & 0xFF);

    seq.addr  = ctx->slave_address << 1; // SiLabs expects 8-bit shifted address
    seq.flags = I2C_FLAG_WRITE;
    seq.buf[0].data = data_buf;
    seq.buf[0].len  = 3;

    ret = I2CSPM_Transfer(sl_i2cspm_mikrobus, &seq);

    return (ret == i2cTransferDone) ? LIGHT5_OK : LIGHT5_ERROR;
}

// Silicon Labs Implementation of light5_read_regs
err_t light5_read_regs ( light5_t *ctx, uint8_t reg, uint16_t *data_out, uint8_t len ) 
{
    I2C_TransferSeq_TypeDef seq;
    I2C_TransferReturn_TypeDef ret;
    uint8_t data_buf[36] = {0};

    if ((len > 18) || (NULL == data_out)) {
        return LIGHT5_ERROR;
    }

    seq.addr  = ctx->slave_address << 1;
    seq.flags = I2C_FLAG_WRITE_READ;
    seq.buf[0].data = &reg;
    seq.buf[0].len  = 1;
    seq.buf[1].data = data_buf;
    seq.buf[1].len  = len * 2;

    ret = I2CSPM_Transfer(sl_i2cspm_mikrobus, &seq);

    if (ret == i2cTransferDone) {
        for (uint8_t cnt = 0; cnt < len; cnt++) {
            data_out[cnt] = ((uint16_t)data_buf[cnt * 2] << 8) | data_buf[(cnt * 2) + 1];
        }
        return LIGHT5_OK;
    }
    return LIGHT5_ERROR;
}

// Returns the logic state of PB3
uint8_t light5_get_int_pin ( light5_t *ctx )
{
    return (uint8_t)GPIO_PinInGet(ctx->int_port, ctx->int_pin);
}

err_t light5_read_reg ( light5_t *ctx, uint8_t reg, uint16_t *data_out )
{
    // Calls the SiLabs-ported read_regs function with a length of 1
    return light5_read_regs( ctx, reg, data_out, 1 );
}

err_t light5_check_communication ( light5_t *ctx )
{
    uint16_t device_id = 0;
    if ( LIGHT5_OK == light5_read_reg ( ctx, LIGHT5_REG_DEVICE_ID, &device_id ) )
    {
        if ( LIGHT5_DEVICE_ID == device_id )
        {
            return LIGHT5_OK;
        }
    }
    return LIGHT5_ERROR;
}

err_t light5_read_raw_data ( light5_t *ctx, uint8_t ch_sel, light5_raw_data_t *data_out )
{
    uint16_t reg_data[ 2 ] = { 0 };
    err_t error_flag = light5_read_regs ( ctx, LIGHT5_REG_CH0_EXP_RESMSB + ( ch_sel * 2 ), reg_data, 2 );
    if ( LIGHT5_OK == error_flag )
    {
        data_out->exponent = ( uint8_t ) ( ( reg_data[ 0 ] >> 12 ) & 0x0F );
        data_out->mantissa = ( ( uint32_t ) ( reg_data[ 0 ] & 0x0FFF ) << 8 ) | ( ( reg_data[ 1 ] >> 8 ) & 0xFF );
        data_out->counter = ( uint8_t ) ( ( reg_data[ 1 ] >> 4 ) & 0x0F );
        data_out->crc = ( uint8_t ) ( reg_data[ 1 ] & 0x0F );
    }
    return error_flag;
}

err_t light5_read_adc_data ( light5_t *ctx, light5_adc_data_t *data_out )
{
    uint16_t reg_data[ 4 ] = { 0 };
    light5_raw_data_t ch_data[ 2 ];
    err_t error_flag = light5_read_regs ( ctx, LIGHT5_REG_CH0_EXP_RESMSB, reg_data, 4 );
    for ( uint8_t ch_sel = LIGHT5_CHANNEL_0; ch_sel <= LIGHT5_CHANNEL_1; ch_sel++ )
    {
        ch_data[ ch_sel ].exponent = ( uint8_t ) ( ( reg_data[ ch_sel * 2 ] >> 12 ) & 0x0F );
        ch_data[ ch_sel ].mantissa = ( ( uint32_t ) ( reg_data[ ch_sel * 2 ] & 0x0FFF ) << 8 ) | 
                                     ( ( reg_data[ ( ch_sel * 2 ) + 1 ] >> 8 ) & 0xFF );
        ch_data[ ch_sel ].counter = ( uint8_t ) ( ( reg_data[ ( ch_sel * 2 ) + 1 ] >> 4 ) & 0x0F );
        ch_data[ ch_sel ].crc = ( uint8_t ) ( reg_data[ ( ch_sel * 2 ) + 1 ] & 0x0F );
    }
    if ( LIGHT5_OK == error_flag )
    {
        data_out->ch0 = ch_data[ 0 ].mantissa << ch_data[ 0 ].exponent;
        data_out->ch1 = ch_data[ 1 ].mantissa << ch_data[ 1 ].exponent;
    }
    return error_flag;
}

err_t light5_read_data ( light5_t *ctx, light5_data_t *data_out )
{
    light5_adc_data_t adc_data;
    err_t error_flag = light5_read_adc_data ( ctx, &adc_data );
    if ( LIGHT5_OK == error_flag )
    {
        data_out->lux = ( adc_data.ch0 * LIGHT5_COEF_LUX );
        data_out->wide_band = ( adc_data.ch1 * LIGHT5_COEF_UW_CM2 );
    }
    return error_flag;
}

// ------------------------------------------------------------------------- END