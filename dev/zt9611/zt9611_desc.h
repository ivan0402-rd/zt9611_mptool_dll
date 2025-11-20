#ifndef __ZT9611_DESC_H__
#define __ZT9611_DESC_H__

#pragma pack(1)
struct zt9611_txd {
    uint32_t upatterntx; // dw0

    // dw1
    union {
        uint32_t dw1;
        struct {
            uint32_t data_type : 2;
            uint32_t ac : 3;   // txq
            uint32_t is_sec : 1;
            uint32_t is_vip : 1;
            uint32_t no_cck : 1;
            uint32_t resv : 2;
            uint32_t soft_agg : 1;
            uint32_t amsdu : 1;
            uint32_t tx_control_header : 1;
            uint32_t padding : 3;
            uint32_t soft_agg_pktnum : 8;
            uint32_t vif_idx : 8;
        } dw1_bf;
    };

    // dw2
    uint16_t packet_len;
    uint16_t sn;

    // dw3
    union {
        uint32_t dw3;
        struct {
            uint32_t whichdescriptor : 2;
            uint32_t ampdu : 1;
            uint32_t frame_ctl : 2;
            uint32_t resv : 11;
            uint32_t tid : 8;
            uint32_t staid : 8;
        } dw3_bf;
    };

    // dw4
    union {
        uint32_t phy_flags;
        struct {
            uint32_t mcsindex : 7;
            uint32_t bw : 2;
            uint32_t heGiType : 2;
            uint32_t formatMod : 3;
            uint32_t resv : 18;
        } dw4_bf;
    };

    // dw5
    union {
        uint32_t key_info;
        struct {
            uint32_t keySRamIndexRA : 10;
            uint32_t keySRamIndex : 10;
            uint32_t resv : 12;
        } dw5_bf;
    };

    uint32_t phyctrlinfo; // dw6
    uint32_t macctrlinfo1; // dw7

    // dw8
    union {
        uint32_t macctrlinfo2;
        struct {
            uint32_t tsValid : 1;
            uint32_t type : 2;
            uint32_t subtype : 4;
            uint32_t resv : 1;
            uint32_t interrupEnTx : 1;
            uint32_t nBlankMDelimiters : 10;
            uint32_t whichDescriptor : 2;
            uint32_t aMpdu : 1;
            uint32_t underBASetup : 1;
            uint32_t dontTouchFCS : 1;
            uint32_t dontTouchDTIM : 1;
            uint32_t dontTouchTSF : 1;
            uint32_t dontTouchHTC : 1;
            uint32_t dontTouchQos : 1;
            uint32_t dontTouchDur : 1;
            uint32_t dontTouchFC : 1;
            uint32_t dontEncrypt : 1;
            uint32_t dontGenerateMH : 1;
        } dw8_bf;
    };

    // dw9
    uint16_t pkt_type : 5;
    uint16_t hostid : 5;
    uint16_t rsv : 6;
    uint16_t checksum;
};
#pragma pack()

#define ZT9611_TXD_PATTERN      0x83677384
#define ZT9611_TXD_LENGTH       sizeof(struct zt9611_txd)


#pragma pack(1)
struct mpdu_status
{
    uint32_t    rx_vect2_valid : 1;
    uint32_t    resp_frame : 1;
    uint32_t    decryption_type : 4;

    uint32_t    decryption_err : 1;
    uint32_t    undef_err : 1;
    uint32_t    fcs_err : 1;
    uint32_t    addr_mismatch : 1;
    uint32_t    ga_frame : 1;
    uint32_t    current_ac : 2;

    uint32_t    frm_successful_rx : 1;
    uint32_t    desc_done_rx : 1;
    uint32_t    key_sram_index : 10;
    uint32_t    key_sram_v : 1;
    uint32_t    type : 2;
    uint32_t    subtype : 4;
};

struct phy_info_desc {
    /** PHY channel information 1 */
    uint32_t    phy_band : 8;
    uint32_t    phy_channel_type : 8;
    uint32_t    phy_prim20_freq : 16;
    /** PHY channel information 2 */
    uint32_t    phy_center1_freq : 16;
    uint32_t    phy_center2_freq : 16;
};

struct rx_leg_vect
{
    uint8_t    dyn_bw_in_non_ht     : 1;
    uint8_t    chn_bw_in_non_ht     : 2;
    uint8_t    rsvd_nht             : 4;
    uint8_t    lsig_valid           : 1;
};

struct rx_ht_vect
{
    uint16_t   sounding             : 1;
    uint16_t   smoothing            : 1;
    uint16_t   short_gi             : 1;
    uint16_t   aggregation          : 1;
    uint16_t   stbc                 : 1;
    uint16_t   num_extn_ss          : 2;
    uint16_t   lsig_valid           : 1;
    uint16_t   mcs                  : 7;
    uint16_t   fec                  : 1;
    uint16_t   length               :16;
};

struct rx_vht_vect
{
    uint8_t   sounding              : 1;
    uint8_t   beamformed            : 1;
    uint8_t   short_gi              : 1;
    uint8_t   rsvd_vht1             : 1;
    uint8_t   stbc                  : 1;
    uint8_t   doze_not_allowed      : 1;
    uint8_t   first_user            : 1;
    uint8_t   rsvd_vht2             : 1;
    uint16_t  partial_aid           : 9;
    uint16_t  group_id              : 6;
    uint16_t  rsvd_vht3             : 1;
    uint32_t  mcs                   : 4;
    uint32_t  nss                   : 3;
    uint32_t  fec                   : 1;
    uint32_t  length                :20;
    uint32_t  rsvd_vht4             : 4;
};

struct rx_he_vect
{
    uint8_t   sounding              : 1;
    uint8_t   beamformed            : 1;
    uint8_t   gi_type               : 2;
    uint8_t   stbc                  : 1;
    uint8_t   rsvd_he1              : 3;

    uint8_t   uplink_flag           : 1;
    uint8_t   beam_change           : 1;
    uint8_t   dcm                   : 1;
    uint8_t   he_ltf_type           : 2;
    uint8_t   doppler               : 1;
    uint8_t   rsvd_he2              : 2;

    uint8_t   bss_color             : 6;
    uint8_t   rsvd_he3              : 2;

    uint8_t   txop_duration         : 7;
    uint8_t   rsvd_he4              : 1;

    uint8_t   pe_duration           : 4;
    uint8_t   spatial_reuse         : 4;

    uint8_t  rsvd_he5               : 8;

    uint32_t  mcs                   : 4;
    uint32_t  nss                   : 3;
    uint32_t  fec                   : 1;
    uint32_t  length                :20;
    uint32_t  rsvd_he6              : 4;
};

struct rx_vector_1 {
    uint8_t     format_mod         : 4;
    uint8_t     ch_bw              : 3;
    uint8_t     pre_type           : 1;
    uint8_t     antenna_set        : 8;
    int         rssi_leg           : 8;
    uint32_t    leg_length         :12;
    uint32_t    leg_rate           : 4;
    int         rssi1              : 8;

    union
    {
        struct rx_leg_vect leg;
        struct rx_ht_vect ht;
        struct rx_vht_vect vht;
        struct rx_he_vect he;
    };
};

struct rx_vector_2 {
    /** Receive Vector 2a */
    uint32_t    rcpi1 : 8;
    uint32_t    rcpi2 : 8;
    uint32_t    rcpi3 : 8;
    uint32_t    rcpi4 : 8;

    /** Receive Vector 2b */
    uint32_t    evm1 : 8;
    uint32_t    evm2 : 8;
    uint32_t    evm3 : 8;
    uint32_t    evm4 : 8;

    /* listv200-b020 add */
    uint32_t    recvec2c;
    uint32_t    recvec2d;

    /* listv200-b030 add */
    uint32_t    succ_mpdu_cnt : 9;
    uint32_t    total_mpdu_cnt : 9;
    uint32_t    resv : 13;
    uint32_t    ba_all_ack_ind : 1;
};

struct phy_status {
    /** Receive Vector 1 (4dw) */
    struct rx_vector_1 rx_vect1;
    /** Receive Vector 2 new (5dw)*/
    struct rx_vector_2 rx_vect2;
};

struct zt9611_rxd {
    /* DW0 */
    uint32_t     unique_pattern;
    /* DW1 */
    uint32_t     datatype : 2;
    uint32_t     sideroad_type : 4;
    uint32_t     jump_flag : 1;
    uint32_t     phystatus : 1;
    uint32_t     dw_fw_index : 2;
    uint32_t     soft_agg : 1;
    uint32_t     align_offset : 4;
    uint32_t     rx_done : 1;
    uint32_t     soft_agg_pkt_num : 8;
    uint32_t     seq_num : 8;
    /* DW2 */
    uint32_t packet_length : 16;
    uint32_t reserved2 : 8;
    uint32_t  mpdu_cnt : 6;
    uint32_t  ampdu_cnt : 2;
    /* DW3 */
    uint32_t to_jump_addr : 16;
    uint32_t from_jump_addr : 16;
    /* DW4 */
    uint32_t tsf_lo;
    /* DW5 */
    uint32_t tsf_hi;
    /* DW6 */
    struct mpdu_status state_info;
    /* DW7-DW8 */
    struct phy_info_desc phy_info;

    /* DW9 */
    uint16_t  reserved3;
    uint16_t  checksum;
};
#pragma pack()

#define RX_UNIQUE_PATTERN  (0x83677382)
#define ZT9611_RXD_LENGTH           sizeof(struct zt9611_rxd)

struct zt9611_sideroad_txd {
    /* DW0 */
    uint32_t     data_type : 2;
    uint32_t     rsv : 8;
    uint32_t     fw_eop : 1;
    uint32_t     fw_sop : 1;
    uint32_t     fw_index : 1;
    uint32_t     rsv1 : 1;
    uint32_t     reg_ctrl : 1;
    uint32_t     reg_len : 3;
    uint32_t     hwseq_en : 1;
    uint32_t     seq : 12;
    uint32_t     rsv2 : 1;

    /* DW1 */
    uint32_t     dw1;

    /* DW2 */
    uint16_t     pkt_len;
    uint16_t     rsv3;

    /* DW3 */
    uint32_t     dw3;

    /* DW4 */
    uint16_t     rsv4;
    uint16_t     checksum;
};
#define ZT9611_SIDEROAD_TXD_LENGTH  sizeof(struct zt9611_sideroad_txd)

struct zt9611_sideroad_rxd {
    /* DW0 */
    uint32_t     data_type : 2;
    uint32_t     siderd_type : 8;
    uint32_t     rsvd1 : 4;
    uint32_t     drive_info_size : 4;
    uint32_t     rsvd2 : 1;
    uint32_t     crc32 : 1;
    uint32_t     seq : 12;
    /* DW1 */
    uint32_t     pkt_len : 14;
    uint32_t     rsvd3 : 3;
    uint32_t     rsvd4 : 6;
    uint32_t     swdec : 1;
    uint32_t     security : 3;
    uint32_t     qos : 1;
    uint32_t     qos_pri : 4;
    /* DW2 */
    uint32_t     rx_rate : 7;
    uint32_t     rsvd5 : 9;
    uint32_t     rpt_sel : 1;
    uint32_t     amsdu : 1;
    uint32_t     more_data : 1;
    uint32_t     more_frag : 1;
    uint32_t     frag : 4;
    uint32_t     usb_agg_pktnum : 8;
    /* DW3 */
    uint32_t     rsvd6;
};

#define ZT9611_SIDEROAD_RXD_LENGTH  sizeof(struct zt9611_sideroad_rxd)
#define RXDESC_OFFSET_NEW      16
#define RXDESC_PACK_LEN        4

#define TXDESC_PACK_LEN        4
#define TXDESC_SIZE_SIDEROAD   20

#define TRANSFER_BLOCK_SIZE    512
#define FW_BLOCK_SIZE           (TRANSFER_BLOCK_SIZE - TXDESC_SIZE_SIDEROAD - TXDESC_PACK_LEN)

#define MDM_PHY_CONFIG_TRIDENT     0
#define MDM_PHY_CONFIG_ELMA        1
#define MDM_PHY_CONFIG_KARST       2

/* AGC (trident) */
#define AGC_RWNXAGCCNTL_ADDR                0x00C02060
#define RIU_RWNXAGCCNTL_ADDR                0x00C0B390


#endif
