/* sd_card_spi.h
Copyright 2021 Carl John Kugler III

Licensed under the Apache License, Version 2.0 (the License); you may not use
this file except in compliance with the License. You may obtain a copy of the
License at

   http://www.apache.org/licenses/LICENSE-2.0
Unless required by applicable law or agreed to in writing, software distributed
under the License is distributed on an AS IS BASIS, WITHOUT WARRANTIES OR
CONDITIONS OF ANY KIND, either express or implied. See the License for the
specific language governing permissions and limitations under the License.
*/

#pragma once

#include "sd_card.h"
#include "sd_card_constants.h"  // block_dev_err_t (bienenlogger patch)

#ifdef __cplusplus
extern "C" {
#endif

void sd_spi_ctor(sd_card_t *sd_card_p);  // Constructor for sd_card_t
uint32_t sd_go_idle_state(sd_card_t *sd_card_p);

/* bienenlogger patch: emergency abort of a multiple block write (power failure).
 *
 * sd_spi_abort_request() may be called at any time, also from an interrupt or the other core. From then on
 * write_blocks() starts no further 512-byte sector: the sector being transferred is completed, then it returns
 * SD_BLOCK_DEVICE_ERROR_ABORTED without the usual error handling (no Stop Tran, no ACMD22, no retries), and
 * every busy wait ends at deadline_us32 at the latest. deadline_us32 is a time_us_32() value (wraps after
 * 71 min; only differences are compared).
 *
 * sd_spi_abort_write() then finishes the card access from SRAM: wait until the card is no longer busy with the
 * last sector, send Stop Tran (0xFD) if a CMD25 sequence is open, wait for the busy signal to end
 * (until busy_deadline_us32), deselect. No CMD13, no mutex: the caller must be the only user of the card.
 * *next_sector_p receives the address of the first sector not written by the open CMD25 sequence and
 * *sequence_open_p whether there was one. Returns SD_BLOCK_DEVICE_ERROR_NONE when the card is idle,
 * SD_BLOCK_DEVICE_ERROR_NO_RESPONSE when the deadline expired first (card possibly still programming).
 */
void sd_spi_abort_request(uint32_t deadline_us32);
bool sd_spi_abort_requested(void);
void sd_spi_abort_clear(void);
block_dev_err_t sd_spi_abort_write(sd_card_t *sd_card_p, uint32_t busy_deadline_us32, uint32_t *next_sector_p,
                                   bool *sequence_open_p);

/* bienenlogger patch: read the 512-bit SD Status register with ACMD13 (SD Physical Layer Simplified Specification
 * V6.00, 4.10.2 Table 4-44; SPI response R2, Table 7-4). The 64 bytes are stored as sent by the card (bits 511:504
 * first). An open multiple block write is stopped first. */
block_dev_err_t sd_spi_read_sd_status(sd_card_t *sd_card_p, uint8_t sd_status[64]);

/* bienenlogger patch: internal retries, counted since power-up (never reset, wrap after 2^32).
 * write: write_blocks() repeated a multiple block write after a write error (after Stop Tran and ACMD22).
 * command: a command was sent again because the card did not respond. */
typedef struct {
    uint32_t write;
    uint32_t command;
} sd_spi_retries_t;
void sd_spi_get_retries(sd_spi_retries_t *retries_p);

#ifdef __cplusplus
}
#endif
/* [] END OF FILE */
