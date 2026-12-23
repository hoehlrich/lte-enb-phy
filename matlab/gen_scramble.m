% Golden vectors for PUSCH scrambling (36.211 §5.3.1)
% For each nsubframe, cellid, and rnti, writes the bits lteULScramble
% outputs

rng(1);

nsubframes = [0 3 9];
cellids = [0 100 503];
rntis = [1 61 65523];
n = 1728;

for nsubframe = nsubframes
    for cellid = cellids
        for rnti = rntis 
            in = randi([0, 1], n, 1);
            out = lteULScramble(in, nsubframe, cellid, rnti);
            name = sprintf('ul/scramble_sf%d_cell%d_rnti%d_n%d', nsubframe, cellid, rnti, n);
            cfg = struct('nsubframe', nsubframe, 'cellid', cellid, 'rnti', rnti, 'length', n);
            vec.write([name '_in'], in, 'u8', cfg);
            vec.write([name '_out'], out, 'u8', cfg);
        end
    end
end