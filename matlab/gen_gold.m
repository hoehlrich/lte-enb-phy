% Golden vectors for gold sequence generation (36.211 §7.2)
% For each cinit and output length, writes the bits ltePRBS generates

cinits = [1 5 42 2^30 2^31 - 1];
lengths = [1 32 33 1728 10000];

for cinit = cinits
    for n = lengths
        seq = ltePRBS(cinit, n);
        name = sprintf('seq/gold_cinit%d_n%d', cinit, n);
        cfg = struct('c_init', cinit, 'length', n);
        vec.write(name, seq, 'u8', cfg);
    end
end