% Known vectors for the 16WAM block

rng(1);
txBits = randi([0 1], 2048, 1);
txSymbols = lteSymbolModulate(txBits, '16QAM');

vec.write('mod/16qam_bits', txBits, 'u8', struct('note', 'fixed pattern'));
vec.write('mod/16qam_symbols', txSymbols, 'cf32');