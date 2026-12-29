% Golden vectors for turbo rate matching, 36.212 5.1.4.1
% Sweeps output length (puncturing, full, repetition) and redundancy version
% across representative block sizes and filler counts.

rng(1);

% {K, F, outlens}: block size, filler count, and rate-matched lengths E.
% 1728 and 3456 are 6-RB PUSCH subframe sizes for QPSK and 16QAM.
cases = {
    40,   0,  [50, 132, 300]
    40,   16, [50, 100, 300]
    528,  15, [500, 1728, 3456]
    6144, 63, [3456, 18444, 22000]
};
rvs = 0:3;

for n = 1:size(cases, 1)
    K = cases{n, 1};
    F = cases{n, 2};
    outlens = cases{n, 3};

    bits = randi([0 1], K - F, 1);
    % Toolbox marks filler as -1 so lteRateMatchTurbo skips those positions.
    coded = lteTurboEncode([-ones(F, 1); bits]);

    % Our turbo_encode() writes filler as 0; rate matching skips them using F.
    in_name = sprintf('coding/rate_match_k%d_f%d_in', K, F);
    vec.write(in_name, double(coded == 1), 'u8', struct('block_size', K, 'filler', F));

    for E = outlens
        for rv = rvs
            out = lteRateMatchTurbo(coded, E, rv);
            assert(numel(out) == E);

            name = sprintf('coding/rate_match_k%d_f%d_e%d_rv%d_out', K, F, E, rv);
            cfg = struct('block_size', K, 'filler', F, 'outlen', E, 'rv', rv);
            vec.write(name, out, 'u8', cfg);
        end
    end
end
