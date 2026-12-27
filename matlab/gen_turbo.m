% Known vectors for the turbo encoder, 36.212 5.1.3.2
% Outputs are the three streams back to back, [d0; d1; d2], each K + 4 long.

rng(1);

% Every legal block size (5.1.3-3), no filler. Checks every f1/f2 pair.
% All blocks go in one vector, in the order of Ks.
Ks = [40:8:512, 528:16:1024, 1056:32:2048, 2112:64:6144];
assert(numel(Ks) == 188);

in = cell(numel(Ks), 1);
out = cell(numel(Ks), 1);
for n = 1:numel(Ks)
    in{n} = randi([0 1], Ks(n), 1);
    out{n} = lteTurboEncode(in{n});
    assert(numel(out{n}) == 3 * (Ks(n) + 4));
end

cfg = struct('block_sizes', Ks);
vec.write('coding/turbo_allk_in', vertcat(in{:}), 'u8', cfg);
vec.write('coding/turbo_allk_out', vertcat(out{:}), 'u8', cfg);

% Blocks that start with filler, as [K F].
cases = [40 0; 40 1; 40 16; 528 15; 4096 39; 6144 63];
Table
for n = 1:size(cases, 1)
    K = cases(n, 1);
    F = cases(n, 2);
    bits = randi([0 1], K - F, 1);

    % The Toolbox marks filler as -1 and passes it through to d0 and d1.
    coded = lteTurboEncode([-ones(F, 1); bits]);

    name = sprintf('coding/turbo_k%d_f%d', K, F);
    cfg = struct('block_size', K, 'filler', F);
    % Our segment() writes filler as 0, so store the input that way.
    vec.write([name '_in'], [zeros(F, 1); bits], 'u8', cfg);
    vec.write([name '_out'], coded, 'i32', cfg);
end
